/* the drive of each of the graffiti reader's ports: port n reads drive n */
int backup_ports[8] = {0, 1, 2, 3, 4, 5, 6, 7};

/* the graffiti reader's names, which it finds by offset. six filenames of
 * VMU_NAME_BYTES come first. they are the small, large and xlarge custom
 * graffiti, then the system, VM and network files. four prefixes of
 * VMU_PREFIX_BYTES follow, for the DreamKey files and the numbered small,
 * large and xlarge graffiti. De La's list has a seventh filename before the
 * system file's, JETRADIO_SYS. classify_graffiti_file passes over a file of
 * that name */
#if defined(JGR_JP)
char backup_filenames[] = "JETRADIO_SMA\0"
                          "JETRADIO_LAR\0"
                          "JETRADIO_XLA\0"
                          "JETRADIO_SYS\0"
                          "JETSETDX_SYS\0"
                          "JETSETDX__VM\0"
                          "JETSETDX_NET\0"
                          "PASSPORT.P\0"
                          "JETRADIO_S\0"
                          "JETRADIO_L\0"
                          "JETRADIO_X";
#elif defined(JGR_EU)
char backup_filenames[] = "JETSET___SMA\0"
                          "JETSET___LAR\0"
                          "JETSET___XLA\0"
                          "JETSET___SYS\0"
                          "JETSET____VM\0"
                          "JETSET___NET\0"
                          "DREAMKEY.P\0"
                          "JETSET___S\0"
                          "JETSET___L\0"
                          "JETSET___X";
#else
char backup_filenames[] = "JETGRIND_SMA\0"
                          "JETGRIND_LAR\0"
                          "JETGRIND_XLA\0"
                          "JETGRIND_SYS\0"
                          "JETGRIND__VM\0"
                          "JETGRIND_NET\0"
                          "DREAMKEY.P\0"
                          "JETGRIND_S\0"
                          "JETGRIND_L\0"
                          "JETGRIND_X";
#endif
