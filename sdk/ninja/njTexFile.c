/* texture file reading through a sector buffer */
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "ninja/njtexmem.h"

/* njTexFopen's result where the file doesn't open or can't be sized. the
 * reads fail with -1 */
#define OPEN_FAILED (-2)

/* Ninja exports these variables, though no SDK header declares them */
/* NOLINTBEGIN(misc-use-internal-linkage) */
/* the buffer the reads go through, and its size in bytes and in sectors */
Sint8 *_nj_file_buffer_st = _nj_file_buffer;
Sint32 _nj_file_buffer_max_size = GDD_FS_SCTSIZE;
Sint32 _nj_buffer_sect_size_ = 1;
/* the open file's read state. SHC puts a variable given = 0 in initialized
 * data, not in bss. so these follow the buffer's variables there */
/* @bug a read that ends in whole buffers reads them straight into the caller's
 * memory. _nj_file_sect_ptr_ then names the last of them, though the buffer
 * still holds older sectors. njTexFread2's read to the file's end leaves the
 * same mismatch, with _nj_file_sect_ptr_ at 0. a later read that njTexFseek
 * brings back to the sectors _nj_file_sect_ptr_ names takes the buffer's old
 * bytes */
Sint32 _nj_file_sect_ptr_ = 0; /* the first sector of the last buffer's worth */
Sint32 _nj_sect_max_size_ = 0; /* the file's size in sectors */
Sint32 _nj_file_max_size_ = 0; /* the file's size in bytes */
Sint32 _nj_file_byte_ptr_ = 0; /* the offset of the next byte to read */
Sint32 _nj_buffer_byte_ptr_ = 0; /* that byte's offset in the buffer */
/* the buffer's bytes from _nj_buffer_byte_ptr_ on. at 0, the next read fills
 * the buffer first */
Sint32 _nj_buffer_r_byte_size_ = 0;
Sint32 _nj_buffer_read_flag_ = 0; /* njTexFopen clears it. nothing reads it */

GDFS _nj_file_ptr; /* the open file */
/* NOLINTEND(misc-use-internal-linkage) */

/* SHC expands tex_file_read_failed at each read that fails */
#pragma inline(tex_file_read_failed)
static void tex_file_read_failed(void)
{
    _nj_texerr_.gdstat = gdFsGetStat(_nj_file_ptr);
    _nj_texerr_.gderr = gdFsGetErrStat(_nj_file_ptr);
    _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
done:; /* NOLINT(clang-diagnostic-unused-label) */
}

Sint32 njTexFopen(const char *filename)
{
    if ((_nj_file_ptr = gdFsOpen(filename, NULL)) == NULL) {
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return OPEN_FAILED;
    }
    if (!gdFsGetFileSize(_nj_file_ptr, &_nj_file_max_size_)) {
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return OPEN_FAILED;
    }
    _nj_sect_max_size_ =
        (_nj_file_max_size_ + GDD_FS_SCTSIZE - 1) >> SECTOR_SHIFT;
    _nj_file_sect_ptr_ = 0;
    _nj_file_byte_ptr_ = 0;
    _nj_buffer_byte_ptr_ = 0;
    _nj_buffer_r_byte_size_ = 0;
    _nj_buffer_read_flag_ = 0;
    return 0;
}

void njTexFclose(void)
{
    gdFsClose(_nj_file_ptr);
}

Sint32 njTexFread(void *buf, Uint32 size)
{
    Sint32 sector;
    Sint32 offset;
    Sint32 held;
    Sint32 count;
    Uint32 done;

    if (size == 0) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return -1;
    }
    if ((Uint32)_nj_file_max_size_ < _nj_file_byte_ptr_ + size) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return -1;
    }
    sector = _nj_file_byte_ptr_ / _nj_file_buffer_max_size;
    offset = _nj_file_byte_ptr_ - (sector * _nj_file_buffer_max_size);
    held = _nj_file_sect_ptr_ / _nj_buffer_sect_size_;
    if (sector != held || _nj_buffer_r_byte_size_ == 0) {
        sector *= _nj_buffer_sect_size_;
        if (gdFsSeek(_nj_file_ptr, sector, GDD_SEEK_SET)) {
            _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
            return -1;
        }
        if (gdFsRead(_nj_file_ptr, _nj_buffer_sect_size_, _nj_file_buffer_st)) {
            tex_file_read_failed();
            return -1;
        }
        _nj_file_sect_ptr_ = sector;
    }
    if (offset != _nj_buffer_byte_ptr_) {
        _nj_buffer_byte_ptr_ = offset;
    }
    _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    if ((Uint32)_nj_buffer_r_byte_size_ >= size) {
        njMemCopy(buf,
                  (void *)((Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_),
                  size);
        _nj_buffer_byte_ptr_ += size;
        _nj_file_byte_ptr_ += size;
        _nj_buffer_r_byte_size_ =
            _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    } else {
        done = 0;
        if (_nj_buffer_r_byte_size_ != 0) {
            njMemCopy(
                buf,
                (void *)((Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_),
                _nj_buffer_r_byte_size_);
            done = _nj_buffer_r_byte_size_;
            _nj_file_byte_ptr_ += _nj_buffer_r_byte_size_;
        }
        if (size > done) {
            do {
                if (size - done > (Uint32)_nj_file_buffer_max_size) {
                    count = (size - done) / _nj_file_buffer_max_size;
                    if (gdFsRead(_nj_file_ptr, count * _nj_buffer_sect_size_,
                                 (void *)((Uint32)buf + done))) {
                        tex_file_read_failed();
                        return -1;
                    }
                    done += count * _nj_file_buffer_max_size;
                    _nj_file_byte_ptr_ += count * _nj_file_buffer_max_size;
                    _nj_file_sect_ptr_ += count * _nj_buffer_sect_size_;
                    _nj_buffer_byte_ptr_ = 0;
                } else {
                    count = size - done;
                    if (gdFsRead(_nj_file_ptr, _nj_buffer_sect_size_,
                                 _nj_file_buffer_st)) {
                        tex_file_read_failed();
                        return -1;
                    }
                    njMemCopy((void *)((Uint32)buf + done), _nj_file_buffer_st,
                              count);
                    _nj_file_byte_ptr_ += count;
                    _nj_file_sect_ptr_ += _nj_buffer_sect_size_;
                    _nj_buffer_byte_ptr_ = count;
                    _nj_buffer_r_byte_size_ =
                        _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
                    done += count;
                }
            } while (size > done);
        }
    }
    return 1;
}

Sint32 njTexFread2(void *buf, Uint32 size)
{
    Sint32 sector;
    Sint32 offset;
    Sint32 held;
    Sint32 count;
    Sint32 bytes;
    Uint32 done;

    if (size == 0) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return -1;
    }
    if ((Uint32)_nj_file_max_size_ < _nj_file_byte_ptr_ + size) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return -1;
    }
    sector = _nj_file_byte_ptr_ / _nj_file_buffer_max_size;
    offset = _nj_file_byte_ptr_ - (sector * _nj_file_buffer_max_size);
    held = _nj_file_sect_ptr_ / _nj_buffer_sect_size_;
    if (sector != held || _nj_buffer_r_byte_size_ == 0) {
        sector *= _nj_buffer_sect_size_;
        if (gdFsSeek(_nj_file_ptr, sector, GDD_SEEK_SET)) {
            _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
            return -1;
        }
        if (gdFsRead(_nj_file_ptr, _nj_buffer_sect_size_, _nj_file_buffer_st)) {
            tex_file_read_failed();
            return -1;
        }
        _nj_file_sect_ptr_ = sector;
    }
    if (offset != _nj_buffer_byte_ptr_) {
        _nj_buffer_byte_ptr_ = offset;
    }
    _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    if ((Uint32)_nj_buffer_r_byte_size_ >= size) {
        njMemCopy(buf,
                  (void *)((Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_),
                  size);
        _nj_buffer_byte_ptr_ += size;
        _nj_file_byte_ptr_ += size;
        _nj_buffer_r_byte_size_ =
            _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    } else {
        done = 0;
        if (_nj_buffer_r_byte_size_ != 0) {
            njMemCopy(
                buf,
                (void *)((Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_),
                _nj_buffer_r_byte_size_);
            done = _nj_buffer_r_byte_size_;
            _nj_file_byte_ptr_ += _nj_buffer_r_byte_size_;
        }
        /* the rest of the read lies past the buffer. where it ends at the
         * file's end, it goes straight into buf as whole sectors. buf then
         * takes up to GDD_FS_SCTSIZE - 1 bytes past its size. it must have room
         * for them. gdFsRead's result goes unchecked. _nj_file_byte_ptr_
         * is left at the end of the last sector read, at or past the file's
         * end */
        if (size - done >= (Uint32)(_nj_file_max_size_ - _nj_file_byte_ptr_)) {
            count = (size - done + GDD_FS_SCTSIZE - 1) >> SECTOR_SHIFT;
            gdFsRead(_nj_file_ptr, count, (void *)((Uint32)buf + done));
            bytes = count << SECTOR_SHIFT;
            _nj_file_byte_ptr_ += bytes;
            _nj_file_sect_ptr_ = 0;
            _nj_buffer_byte_ptr_ = 0;
        } else if (size > done) {
            do {
                if (size - done > (Uint32)_nj_file_buffer_max_size) {
                    count = (size - done) / _nj_file_buffer_max_size;
                    if (gdFsRead(_nj_file_ptr, count * _nj_buffer_sect_size_,
                                 (void *)((Uint32)buf + done))) {
                        tex_file_read_failed();
                        return -1;
                    }
                    done += count * _nj_file_buffer_max_size;
                    _nj_file_byte_ptr_ += count * _nj_file_buffer_max_size;
                    _nj_file_sect_ptr_ += count * _nj_buffer_sect_size_;
                    _nj_buffer_byte_ptr_ = 0;
                } else {
                    count = size - done;
                    if (gdFsRead(_nj_file_ptr, _nj_buffer_sect_size_,
                                 _nj_file_buffer_st)) {
                        tex_file_read_failed();
                        return -1;
                    }
                    njMemCopy((void *)((Uint32)buf + done), _nj_file_buffer_st,
                              count);
                    _nj_file_byte_ptr_ += count;
                    _nj_file_sect_ptr_ += _nj_buffer_sect_size_;
                    _nj_buffer_byte_ptr_ = count;
                    _nj_buffer_r_byte_size_ =
                        _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
                    done += count;
                }
            } while (size > done);
        }
    }
    return 1;
}

void njTexFseek(Sint32 offset, Sint32 type)
{
    switch (type) {
    case GDD_SEEK_CUR:
        _nj_file_byte_ptr_ += offset;
        break;
    case GDD_SEEK_SET:
        _nj_file_byte_ptr_ = offset;
        break;
    case GDD_SEEK_END:
        _nj_file_byte_ptr_ = _nj_file_max_size_ - offset;
        break;
    }
}
