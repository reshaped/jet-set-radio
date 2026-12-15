/* the frame writers of bake.c and add.c, from one body. the includer names
 * its two writers WRITE_ANGLES and WRITE_SHORTS. it names the functions that
 * set one channel WRITE_POSITION, WRITE_ROTATION, WRITE_SCALE and
 * WRITE_SHORT_ROTATION. each joint pushes and pops a matrix that nothing
 * between uses */
void WRITE_ANGLES(Model *model, MotionTrack **out, int frame, MotionState *base,
                  MotionState *overlay)
{
    while (model) {
        Vec3 *position = (*out)->positions;
        Angles *rotation = (*out)->rotations;
        Vec3 *scale = (*out)->scales;
        njPushMatrixEx();
        if ((base->track->channels & CHANNEL_POSITION) ||
            (overlay->track->channels & CHANNEL_POSITION)) {
            position = vec_at(position, frame);
            WRITE_POSITION(model, position, base, overlay);
            (*out)->channels |= CHANNEL_POSITION;
        } else {
            (*out)->channels &= ~CHANNEL_POSITION;
        }
        if ((base->track->channels & CHANNEL_ROTATION) ||
            (overlay->track->channels & CHANNEL_ROTATION)) {
            rotation = angles_at(rotation, frame);
            WRITE_ROTATION(model, rotation, base, overlay);
            (*out)->channels |= CHANNEL_ROTATION;
        } else {
            (*out)->channels &= ~CHANNEL_ROTATION;
        }
        if ((base->track->channels & CHANNEL_SCALE) ||
            (overlay->track->channels & CHANNEL_SCALE)) {
            scale = vec_at(scale, frame);
            WRITE_SCALE(model, scale, base, overlay);
            (*out)->channels |= CHANNEL_SCALE;
        } else {
            (*out)->channels &= ~CHANNEL_SCALE;
        }
        ++*out;
        ++base->track;
        ++overlay->track;
        if (model->child) {
            WRITE_ANGLES(model->child, out, frame, base, overlay);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void WRITE_SHORTS(Model *model, MotionTrack **out, int frame, MotionState *base,
                  MotionState *overlay)
{
    while (model) {
        Vec3 *position = (*out)->positions;
        ShortAngles *rotation = (*out)->rotations;
        Vec3 *scale = (*out)->scales;
        njPushMatrixEx();
        if ((base->track->channels & CHANNEL_POSITION) ||
            (overlay->track->channels & CHANNEL_POSITION)) {
            position = vec_at(position, frame);
            WRITE_POSITION(model, position, base, overlay);
            (*out)->channels |= CHANNEL_POSITION;
        } else {
            (*out)->channels &= ~CHANNEL_POSITION;
        }
        if ((base->track->channels & CHANNEL_SHORT_ANGLES) ||
            (overlay->track->channels & CHANNEL_SHORT_ANGLES)) {
            Angles value;
            /* CodeWarrior's arm computes the key's byte offset before the
             * call, as the original's code does */
#ifdef __MWERKS__
            unsigned offset = ((frame << 1) + (unsigned)frame) * 2;
#endif
            WRITE_SHORT_ROTATION(model, &value, base, overlay);
#ifdef __MWERKS__
            *(short *)((char *)&rotation->x + offset) = value.x;
            *(short *)((char *)&rotation->y + offset) = value.y;
            *(short *)((char *)&rotation->z + offset) = value.z;
#else
            rotation[frame].x = value.x;
            rotation[frame].y = value.y;
            rotation[frame].z = value.z;
#endif
            (*out)->channels |= CHANNEL_SHORT_ANGLES;
        } else {
            (*out)->channels &= ~CHANNEL_SHORT_ANGLES;
        }
        if ((base->track->channels & CHANNEL_SCALE) ||
            (overlay->track->channels & CHANNEL_SCALE)) {
            scale = vec_at(scale, frame);
            WRITE_SCALE(model, scale, base, overlay);
            (*out)->channels |= CHANNEL_SCALE;
        } else {
            (*out)->channels &= ~CHANNEL_SCALE;
        }
        ++*out;
        ++base->track;
        ++overlay->track;
        if (model->child) {
            WRITE_SHORTS(model->child, out, frame, base, overlay);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
