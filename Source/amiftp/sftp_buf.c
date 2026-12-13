/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright 2026 amigazen project
 *
 * buf.c - SSH wire types over fixed-size buffers.
 */

#include "sftp_sys.h"
#include "sftp_buf.h"

unsigned long
get_u32(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16)
        | ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

void
put_u32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

void
sb_init(struct sbuf *b, unsigned char *mem, unsigned long cap)
{
    b->p = mem;
    b->len = 0;
    b->cap = cap;
    b->err = 0;
}

void
sb_bytes(struct sbuf *b, const void *p, unsigned long n)
{
    if (b->err || n > b->cap - b->len) {
        b->err = 1;
        return;
    }
    memcpy(b->p + b->len, p, n);
    b->len += n;
}

void
sb_u8(struct sbuf *b, unsigned int v)
{
    unsigned char c = (unsigned char)v;

    sb_bytes(b, &c, 1);
}

void
sb_u32(struct sbuf *b, unsigned long v)
{
    unsigned char t[4];

    put_u32(t, v);
    sb_bytes(b, t, 4);
}

void
sb_string(struct sbuf *b, const void *p, unsigned long n)
{
    sb_u32(b, n);
    sb_bytes(b, p, n);
}

void
sb_cstr(struct sbuf *b, const char *s)
{
    sb_string(b, s, strlen(s));
}

/* unsigned magnitude as mpint: no leading zeros, 0x00 if the top bit is set */
void
sb_mpint(struct sbuf *b, const unsigned char *v, unsigned long n)
{
    while (n > 0 && v[0] == 0) {
        v++;
        n--;
    }
    if (n > 0 && (v[0] & 0x80)) {
        sb_u32(b, n + 1);
        sb_u8(b, 0);
    } else {
        sb_u32(b, n);
    }
    sb_bytes(b, v, n);
}

void
rb_init(struct rbuf *b, const unsigned char *p, unsigned long len)
{
    b->p = p;
    b->len = len;
    b->pos = 0;
    b->err = 0;
}

unsigned int
rb_u8(struct rbuf *b)
{
    if (b->err || b->pos >= b->len) {
        b->err = 1;
        return 0;
    }
    return b->p[b->pos++];
}

unsigned long
rb_u32(struct rbuf *b)
{
    unsigned long v;

    if (b->err || b->len - b->pos < 4) {
        b->err = 1;
        return 0;
    }
    v = get_u32(b->p + b->pos);
    b->pos += 4;
    return v;
}

unsigned long
rb_string(struct rbuf *b, const unsigned char **p)
{
    unsigned long n;

    n = rb_u32(b);
    if (b->err || n > b->len - b->pos) {
        b->err = 1;
        *p = b->p;
        return 0;
    }
    *p = b->p + b->pos;
    b->pos += n;
    return n;
}

void
rb_cstr(struct rbuf *b, char *dst, unsigned long dlen)
{
    const unsigned char *s;
    unsigned long n;

    n = rb_string(b, &s);
    if (n > dlen - 1)
        n = dlen - 1;
    memcpy(dst, s, n);
    dst[n] = 0;
}

void
rb_mpint_fixed(struct rbuf *b, unsigned char *dst, unsigned long dlen)
{
    const unsigned char *s;
    unsigned long n;

    n = rb_string(b, &s);
    while (n > 0 && s[0] == 0) {
        s++;
        n--;
    }
    if (n > dlen) {
        b->err = 1;
        return;
    }
    memset(dst, 0, dlen - n);
    memcpy(dst + (dlen - n), s, n);
}

int
namelist_has(const unsigned char *list, unsigned long n, const char *name)
{
    unsigned long i, start, nl;

    nl = strlen(name);
    start = 0;
    for (i = 0; i <= n; i++) {
        if (i == n || list[i] == ',') {
            if (i - start == nl && memcmp(list + start, name, nl) == 0)
                return 1;
            start = i + 1;
        }
    }
    return 0;
}

int
namelist_pick(const char *client, const unsigned char *server,
              unsigned long slen, char *out, unsigned long olen)
{
    const char *p, *e;
    unsigned long n;

    p = client;
    while (*p) {
        e = strchr(p, ',');
        n = e ? (unsigned long)(e - p) : strlen(p);
        if (n < olen) {
            memcpy(out, p, n);
            out[n] = 0;
            if (namelist_has(server, slen, out))
                return 1;
        }
        if (e == NULL)
            break;
        p = e + 1;
    }
    out[0] = 0;
    return 0;
}
