/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright 2026 amigazen project
 *
 * buf.h - SSH wire types (RFC 4251 section 5) over fixed-size buffers.
 *
 * Writers never grow: on overflow they set err and stop writing, so a
 * sequence of puts needs only one check at the end.  Readers likewise set
 * err on a short or malformed buffer and return zeros.
 */
#ifndef SSH_BUF_H
#define SSH_BUF_H

/* Vendored from AmiSSH Source/core/buf.h for AmiFTP SFTP support. */

struct sbuf {
    unsigned char *p;
    unsigned long len;
    unsigned long cap;
    int err;
};

struct rbuf {
    const unsigned char *p;
    unsigned long len;
    unsigned long pos;
    int err;
};

void sb_init(struct sbuf *b, unsigned char *mem, unsigned long cap);
void sb_u8(struct sbuf *b, unsigned int v);
void sb_u32(struct sbuf *b, unsigned long v);
void sb_bytes(struct sbuf *b, const void *p, unsigned long n);
void sb_string(struct sbuf *b, const void *p, unsigned long n);
void sb_cstr(struct sbuf *b, const char *s);
void sb_mpint(struct sbuf *b, const unsigned char *v, unsigned long n);

void rb_init(struct rbuf *b, const unsigned char *p, unsigned long len);
unsigned int  rb_u8(struct rbuf *b);
unsigned long rb_u32(struct rbuf *b);
/* points *p into the buffer; returns the length */
unsigned long rb_string(struct rbuf *b, const unsigned char **p);
/* copies a string into dst as a C string (truncated to dlen-1) */
void rb_cstr(struct rbuf *b, char *dst, unsigned long dlen);
/* mpint magnitude into dst (left padded to dlen bytes) */
void rb_mpint_fixed(struct rbuf *b, unsigned char *dst, unsigned long dlen);

unsigned long get_u32(const unsigned char *p);
void put_u32(unsigned char *p, unsigned long v);

/* name-list helpers: is name in the comma separated list (p, n)? */
int  namelist_has(const unsigned char *list, unsigned long n, const char *name);
/* first client name (from a C string list) that the server list has */
int  namelist_pick(const char *client, const unsigned char *server,
                   unsigned long slen, char *out, unsigned long olen);

#endif
