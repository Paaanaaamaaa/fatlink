#ifndef FATLINK_ERROR_H
#define FATLINK_ERROR_H

typedef enum {
    FL_OK = 0,
    FL_ERR_ARG,
    FL_ERR_NOMEM,
    FL_ERR_IO,
    FL_ERR_TOOBIG,
    FL_ERR_NOTLINK,
    FL_ERR_VERSION,
    FL_ERR_FORMAT,
    FL_ERR_CRC
} fl_status;

const char *fl_strerror(fl_status s);

#endif
