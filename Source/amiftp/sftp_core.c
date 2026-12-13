/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright 2026 amigazen project
 *
 * sftp.c - SFTP version 3 client over an SSH session channel.
 */

#include "sftp_sys.h"
#include "sftp_buf.h"
#include "sftp.h"

#define SFTP_PKT_MAX   (SFTP_IO_MAX + 1024)
#define SFTP_VERSION   3

struct sftp {
    struct sftp_transport t;
    unsigned long req_id;
    unsigned long version;
    unsigned char *in;
    unsigned long in_len;
    unsigned long in_cap;
    unsigned char *pkt;
    unsigned long pkt_cap;
    char last_msg[200];
    unsigned long last_status;
};

/* ---- u64 helpers --------------------------------------------------- */

void
sftp_u64_from_ulong(struct sftp_u64 *u, unsigned long v)
{
    u->hi = 0;
    u->lo = v;
}

void
sftp_u64_add(struct sftp_u64 *u, unsigned long n)
{
    unsigned long lo;

    lo = u->lo + n;
    if (lo < u->lo)
        u->hi++;
    u->lo = lo;
}

int
sftp_u64_is_zero(const struct sftp_u64 *u)
{
    return u->hi == 0 && u->lo == 0;
}

static void
sb_u64(struct sbuf *b, const struct sftp_u64 *u)
{
    sb_u32(b, u->hi);
    sb_u32(b, u->lo);
}

static void
rb_u64(struct rbuf *b, struct sftp_u64 *u)
{
    u->hi = rb_u32(b);
    u->lo = rb_u32(b);
}

const char *
sftp_status_string(unsigned long code)
{
    switch (code) {
    case SSH_FX_OK: return "OK";
    case SSH_FX_EOF: return "EOF";
    case SSH_FX_NO_SUCH_FILE: return "No such file";
    case SSH_FX_PERMISSION_DENIED: return "Permission denied";
    case SSH_FX_FAILURE: return "Failure";
    case SSH_FX_BAD_MESSAGE: return "Bad message";
    case SSH_FX_NO_CONNECTION: return "No connection";
    case SSH_FX_CONNECTION_LOST: return "Connection lost";
    case SSH_FX_OP_UNSUPPORTED: return "Operation unsupported";
    default: return "Unknown error";
    }
}

#ifdef AMISSH_HOST
/* ---- static SSH core transport (host builds only) ------------------ */

struct sftp_ssh_ctx {
    struct ssh *s;
    struct ssh_channel *ch;
};

static int
ssh_xf_write(void *ctx, const unsigned char *p, unsigned long n)
{
    struct sftp_ssh_ctx *c = (struct sftp_ssh_ctx *)ctx;
    int r;

    for (;;) {
        r = ssh_channel_write(c->s, c->ch, p, n);
        if (r == SSH_OK)
            return SSH_OK;
        if (r != SSH_ERR_WOULDBLOCK)
            return r;
        if (ssh_want_write(c->s))
            r = ssh_flush_block(c->s);
        else
            r = ssh_fill_block(c->s);
        if (r != SSH_OK)
            return r;
        r = ssh_process(c->s);
        if (r != SSH_OK && r != SSH_ERR_WOULDBLOCK)
            return r;
    }
}

static long
ssh_xf_read(void *ctx, unsigned char *p, unsigned long n)
{
    struct sftp_ssh_ctx *c = (struct sftp_ssh_ctx *)ctx;
    long got;

    got = ssh_channel_read(c->s, c->ch, p, n);
    if (got > 0)
        return got;
    if (c->ch->eof_rcvd || c->ch->closed)
        return SSH_ERR_CLOSED;
    return 0;
}

static int
ssh_xf_pump(void *ctx)
{
    struct sftp_ssh_ctx *c = (struct sftp_ssh_ctx *)ctx;
    int r;

    if (ssh_want_write(c->s)) {
        r = ssh_flush_block(c->s);
        if (r != SSH_OK)
            return r;
    }
    r = ssh_fill_block(c->s);
    if (r != SSH_OK)
        return r;
    return ssh_process(c->s);
}

void
sftp_bind_ssh(struct sftp_transport *t, struct ssh *s, struct ssh_channel *ch)
{
    static struct sftp_ssh_ctx ctx;

    ctx.s = s;
    ctx.ch = ch;
    t->ctx = &ctx;
    t->write = ssh_xf_write;
    t->read = ssh_xf_read;
    t->pump = ssh_xf_pump;
}

/* Note: sftp_bind_ssh uses a static ctx — one SFTP at a time on host. */
#endif /* AMISSH_HOST */

/* ---- lifetime ------------------------------------------------------ */

struct sftp *
sftp_new(struct sftp_transport *t)
{
    struct sftp *sf;

    if (t == NULL || t->write == NULL || t->read == NULL || t->pump == NULL)
        return NULL;
    sf = (struct sftp *)calloc(1, sizeof(*sf));
    if (sf == NULL)
        return NULL;
    sf->t = *t;
    sf->req_id = 1;
    sf->in_cap = SFTP_PKT_MAX + 64;
    sf->pkt_cap = SFTP_PKT_MAX + 64;
    sf->in = (unsigned char *)malloc(sf->in_cap);
    sf->pkt = (unsigned char *)malloc(sf->pkt_cap);
    if (sf->in == NULL || sf->pkt == NULL) {
        free(sf->in);
        free(sf->pkt);
        free(sf);
        return NULL;
    }
    return sf;
}

void
sftp_free(struct sftp *sf)
{
    if (sf == NULL)
        return;
    free(sf->in);
    free(sf->pkt);
    free(sf);
}

/* ---- packet I/O ---------------------------------------------------- */

static int
sftp_fill(struct sftp *sf, unsigned long need)
{
    long n;
    int r;

    while (sf->in_len < need) {
        if (sf->in_len >= sf->in_cap)
            return SSH_ERR_PROTO;
        n = sf->t.read(sf->t.ctx, sf->in + sf->in_len, sf->in_cap - sf->in_len);
        if (n < 0)
            return (int)n;
        if (n == 0) {
            r = sf->t.pump(sf->t.ctx);
            if (r != SSH_OK && r != SSH_ERR_WOULDBLOCK)
                return r;
            continue;
        }
        sf->in_len += (unsigned long)n;
    }
    return SSH_OK;
}

static void
sftp_consume(struct sftp *sf, unsigned long n)
{
    if (n >= sf->in_len) {
        sf->in_len = 0;
        return;
    }
    memmove(sf->in, sf->in + n, sf->in_len - n);
    sf->in_len -= n;
}

static int
sftp_recv_pkt(struct sftp *sf, unsigned char *type, unsigned long *id,
              const unsigned char **body, unsigned long *blen)
{
    unsigned long plen;
    int r;

    r = sftp_fill(sf, 4);
    if (r != SSH_OK)
        return r;
    plen = get_u32(sf->in);
    if (plen < 1 || plen > SFTP_PKT_MAX)
        return SSH_ERR_PROTO;
    r = sftp_fill(sf, 4 + plen);
    if (r != SSH_OK)
        return r;
    *type = sf->in[4];
    if (plen < 5) {
        /* INIT reply is VERSION with no request-id in some drafts;
         * OpenSSH VERSION has no id: type + version [+exts]. */
        *id = 0;
        *body = sf->in + 5;
        *blen = plen - 1;
    } else if (*type == SSH_FXP_VERSION) {
        *id = 0;
        *body = sf->in + 5;
        *blen = plen - 1;
    } else {
        *id = get_u32(sf->in + 5);
        *body = sf->in + 9;
        *blen = plen - 5;
    }
    return SSH_OK;
}

static void
sftp_pkt_done(struct sftp *sf)
{
    unsigned long plen;

    if (sf->in_len < 4)
        return;
    plen = get_u32(sf->in);
    sftp_consume(sf, 4 + plen);
}

static int
sftp_send_raw(struct sftp *sf, const unsigned char *payload,
              unsigned long plen)
{
    unsigned char hdr[4];

    put_u32(hdr, plen);
    if (sf->t.write(sf->t.ctx, hdr, 4) != SSH_OK)
        return SSH_ERR_NET;
    if (plen > 0 && sf->t.write(sf->t.ctx, payload, plen) != SSH_OK)
        return SSH_ERR_NET;
    return SSH_OK;
}

static int
sftp_begin(struct sftp *sf, struct sbuf *b, unsigned char type)
{
    sb_init(b, sf->pkt, sf->pkt_cap);
    sb_u8(b, type);
    sb_u32(b, sf->req_id++);
    return SSH_OK;
}

static int
sftp_attrs_write(struct sbuf *b, const struct sftp_attrs *a)
{
    unsigned long flags;

    if (a == NULL) {
        sb_u32(b, 0);
        return SSH_OK;
    }
    flags = a->flags;
    sb_u32(b, flags);
    if (flags & SSH_FILEXFER_ATTR_SIZE)
        sb_u64(b, &a->size);
    if (flags & SSH_FILEXFER_ATTR_UIDGID) {
        sb_u32(b, a->uid);
        sb_u32(b, a->gid);
    }
    if (flags & SSH_FILEXFER_ATTR_PERMISSIONS)
        sb_u32(b, a->permissions);
    if (flags & SSH_FILEXFER_ATTR_ACMODTIME) {
        sb_u32(b, a->atime);
        sb_u32(b, a->mtime);
    }
    return b->err ? SSH_ERR : SSH_OK;
}

static int
sftp_attrs_read(struct rbuf *r, struct sftp_attrs *a)
{
    memset(a, 0, sizeof(*a));
    a->flags = rb_u32(r);
    if (a->flags & SSH_FILEXFER_ATTR_SIZE)
        rb_u64(r, &a->size);
    if (a->flags & SSH_FILEXFER_ATTR_UIDGID) {
        a->uid = rb_u32(r);
        a->gid = rb_u32(r);
    }
    if (a->flags & SSH_FILEXFER_ATTR_PERMISSIONS)
        a->permissions = rb_u32(r);
    if (a->flags & SSH_FILEXFER_ATTR_ACMODTIME) {
        a->atime = rb_u32(r);
        a->mtime = rb_u32(r);
    }
    /* skip extended attrs if present */
    if (a->flags & 0x80000000UL) {
        unsigned long n, i, el, vl;
        const unsigned char *p;

        n = rb_u32(r);
        for (i = 0; i < n; i++) {
            el = rb_string(r, &p);
            (void)el;
            vl = rb_string(r, &p);
            (void)vl;
        }
    }
    return r->err ? SSH_ERR_PROTO : SSH_OK;
}

static int
sftp_expect(struct sftp *sf, unsigned long want_id, unsigned char *type,
            const unsigned char **body, unsigned long *blen)
{
    unsigned long id;
    int r;

    for (;;) {
        r = sftp_recv_pkt(sf, type, &id, body, blen);
        if (r != SSH_OK)
            return r;
        if (*type == SSH_FXP_VERSION || id == want_id)
            return SSH_OK;
        /* unmatched — discard (should not happen without pipelining) */
        sftp_pkt_done(sf);
    }
}

static int
sftp_status_ok(struct sftp *sf, unsigned long want_id, int allow_eof)
{
    unsigned char type;
    const unsigned char *body;
    unsigned long blen, code;
    struct rbuf r;
    int rc;

    rc = sftp_expect(sf, want_id, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type != SSH_FXP_STATUS) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    code = rb_u32(&r);
    rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
    sf->last_status = code;
    sftp_pkt_done(sf);
    if (code == SSH_FX_OK)
        return SSH_OK;
    if (allow_eof && code == SSH_FX_EOF)
        return SSH_FX_EOF;
    return SSH_ERR;
}

/* ---- public API ---------------------------------------------------- */

int
sftp_init(struct sftp *sf)
{
    struct sbuf b;
    unsigned char type;
    const unsigned char *body;
    unsigned long blen, id;
    struct rbuf r;
    int rc;

    sb_init(&b, sf->pkt, sf->pkt_cap);
    sb_u8(&b, SSH_FXP_INIT);
    sb_u32(&b, SFTP_VERSION);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_recv_pkt(sf, &type, &id, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type != SSH_FXP_VERSION) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    sf->version = rb_u32(&r);
    sftp_pkt_done(sf);
    if (sf->version < 3)
        return SSH_ERR_PROTO;
    return SSH_OK;
}

int
sftp_realpath(struct sftp *sf, const char *path, char *out,
              unsigned long out_len)
{
    struct sbuf b;
    unsigned long rid;
    unsigned char type;
    const unsigned char *body, *fn;
    unsigned long blen, count, n;
    struct rbuf r;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_REALPATH);
    sb_cstr(&b, path ? path : ".");
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_expect(sf, rid, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type == SSH_FXP_STATUS) {
        unsigned long code;
        rb_init(&r, body, blen);
        code = rb_u32(&r);
        rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
        sf->last_status = code;
        sftp_pkt_done(sf);
        return code == SSH_FX_OK ? SSH_OK : SSH_ERR;
    }
    if (type != SSH_FXP_NAME) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    count = rb_u32(&r);
    if (count < 1) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    n = rb_string(&r, &fn);
    if (n >= out_len)
        n = out_len - 1;
    memcpy(out, fn, n);
    out[n] = 0;
    sftp_pkt_done(sf);
    return SSH_OK;
}

static int
sftp_stat_common(struct sftp *sf, unsigned char msg, const char *path,
                 struct sftp_attrs *a)
{
    struct sbuf b;
    unsigned long rid;
    unsigned char type;
    const unsigned char *body;
    unsigned long blen;
    struct rbuf r;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, msg);
    sb_cstr(&b, path);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_expect(sf, rid, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type == SSH_FXP_STATUS) {
        /* re-parse via status helper: packet still pending — handle inline */
        {
            unsigned long code;
            rb_init(&r, body, blen);
            code = rb_u32(&r);
            rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
            sf->last_status = code;
            sftp_pkt_done(sf);
            return code == SSH_FX_OK ? SSH_OK : SSH_ERR;
        }
    }
    if (type != SSH_FXP_ATTRS) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    rc = sftp_attrs_read(&r, a);
    sftp_pkt_done(sf);
    return rc;
}

int
sftp_stat(struct sftp *sf, const char *path, struct sftp_attrs *a)
{
    return sftp_stat_common(sf, SSH_FXP_STAT, path, a);
}

int
sftp_lstat(struct sftp *sf, const char *path, struct sftp_attrs *a)
{
    return sftp_stat_common(sf, SSH_FXP_LSTAT, path, a);
}

int
sftp_setstat(struct sftp *sf, const char *path, const struct sftp_attrs *a)
{
    struct sbuf b;
    unsigned long rid;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_SETSTAT);
    sb_cstr(&b, path);
    sftp_attrs_write(&b, a);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_mkdir(struct sftp *sf, const char *path, unsigned long mode)
{
    struct sbuf b;
    struct sftp_attrs a;
    unsigned long rid;
    int rc;

    memset(&a, 0, sizeof(a));
    a.flags = SSH_FILEXFER_ATTR_PERMISSIONS;
    a.permissions = mode;
    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_MKDIR);
    sb_cstr(&b, path);
    sftp_attrs_write(&b, &a);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_rmdir(struct sftp *sf, const char *path)
{
    struct sbuf b;
    unsigned long rid;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_RMDIR);
    sb_cstr(&b, path);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_remove(struct sftp *sf, const char *path)
{
    struct sbuf b;
    unsigned long rid;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_REMOVE);
    sb_cstr(&b, path);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_rename(struct sftp *sf, const char *oldp, const char *newp)
{
    struct sbuf b;
    unsigned long rid;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_RENAME);
    sb_cstr(&b, oldp);
    sb_cstr(&b, newp);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_opendir(struct sftp *sf, const char *path, char *handle,
             unsigned long *hlen)
{
    struct sbuf b;
    unsigned long rid;
    unsigned char type;
    const unsigned char *body, *h;
    unsigned long blen, n;
    struct rbuf r;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_OPENDIR);
    sb_cstr(&b, path);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_expect(sf, rid, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type == SSH_FXP_STATUS) {
        rb_init(&r, body, blen);
        sf->last_status = rb_u32(&r);
        rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
        sftp_pkt_done(sf);
        return SSH_ERR;
    }
    if (type != SSH_FXP_HANDLE) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    n = rb_string(&r, &h);
    if (n > SFTP_HANDLE_MAX) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    memcpy(handle, h, n);
    *hlen = n;
    sftp_pkt_done(sf);
    return SSH_OK;
}

int
sftp_readdir(struct sftp *sf, const char *handle, unsigned long hlen,
             struct sftp_name *names, int maxn, int *got)
{
    struct sbuf b;
    unsigned long rid, count, i, n;
    unsigned char type;
    const unsigned char *body, *p;
    unsigned long blen;
    struct rbuf r;
    int rc;

    *got = 0;
    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_READDIR);
    sb_string(&b, handle, hlen);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_expect(sf, rid, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type == SSH_FXP_STATUS) {
        unsigned long code;
        rb_init(&r, body, blen);
        code = rb_u32(&r);
        rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
        sf->last_status = code;
        sftp_pkt_done(sf);
        if (code == SSH_FX_EOF)
            return SSH_FX_EOF;
        return SSH_ERR;
    }
    if (type != SSH_FXP_NAME) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    count = rb_u32(&r);
    for (i = 0; i < count && (int)i < maxn; i++) {
        n = rb_string(&r, &p);
        if (n >= SFTP_NAME_MAX)
            n = SFTP_NAME_MAX - 1;
        memcpy(names[i].filename, p, n);
        names[i].filename[n] = 0;
        n = rb_string(&r, &p);
        if (n >= SFTP_PATH_MAX)
            n = SFTP_PATH_MAX - 1;
        memcpy(names[i].longname, p, n);
        names[i].longname[n] = 0;
        if (sftp_attrs_read(&r, &names[i].attrs) != SSH_OK) {
            sftp_pkt_done(sf);
            return SSH_ERR_PROTO;
        }
    }
    *got = (int)(i < count ? i : count);
    /* if more names than maxn, we still consumed the packet */
    while (i < count) {
        n = rb_string(&r, &p);
        (void)n;
        n = rb_string(&r, &p);
        (void)n;
        {
            struct sftp_attrs dump;
            sftp_attrs_read(&r, &dump);
        }
        i++;
    }
    sftp_pkt_done(sf);
    return SSH_OK;
}

int
sftp_closedir(struct sftp *sf, const char *handle, unsigned long hlen)
{
    return sftp_close(sf, handle, hlen);
}

int
sftp_open(struct sftp *sf, const char *path, unsigned long pflags,
          const struct sftp_attrs *a, char *handle, unsigned long *hlen)
{
    struct sbuf b;
    unsigned long rid;
    unsigned char type;
    const unsigned char *body, *h;
    unsigned long blen, n;
    struct rbuf r;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_OPEN);
    sb_cstr(&b, path);
    sb_u32(&b, pflags);
    sftp_attrs_write(&b, a);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_expect(sf, rid, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type == SSH_FXP_STATUS) {
        rb_init(&r, body, blen);
        sf->last_status = rb_u32(&r);
        rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
        sftp_pkt_done(sf);
        return SSH_ERR;
    }
    if (type != SSH_FXP_HANDLE) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    n = rb_string(&r, &h);
    if (n > SFTP_HANDLE_MAX) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    memcpy(handle, h, n);
    *hlen = n;
    sftp_pkt_done(sf);
    return SSH_OK;
}

int
sftp_close(struct sftp *sf, const char *handle, unsigned long hlen)
{
    struct sbuf b;
    unsigned long rid;
    int rc;

    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_CLOSE);
    sb_string(&b, handle, hlen);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_read(struct sftp *sf, const char *handle, unsigned long hlen,
          const struct sftp_u64 *off, unsigned long len,
          unsigned char *out, unsigned long *got)
{
    struct sbuf b;
    unsigned long rid, n;
    unsigned char type;
    const unsigned char *body, *p;
    unsigned long blen;
    struct rbuf r;
    int rc;

    *got = 0;
    if (len > SFTP_IO_MAX)
        len = SFTP_IO_MAX;
    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_READ);
    sb_string(&b, handle, hlen);
    sb_u64(&b, off);
    sb_u32(&b, len);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    rc = sftp_expect(sf, rid, &type, &body, &blen);
    if (rc != SSH_OK)
        return rc;
    if (type == SSH_FXP_STATUS) {
        unsigned long code;
        rb_init(&r, body, blen);
        code = rb_u32(&r);
        rb_cstr(&r, sf->last_msg, sizeof(sf->last_msg));
        sf->last_status = code;
        sftp_pkt_done(sf);
        if (code == SSH_FX_EOF)
            return SSH_FX_EOF;
        return SSH_ERR;
    }
    if (type != SSH_FXP_DATA) {
        sftp_pkt_done(sf);
        return SSH_ERR_PROTO;
    }
    rb_init(&r, body, blen);
    n = rb_string(&r, &p);
    if (n > len)
        n = len;
    memcpy(out, p, n);
    *got = n;
    sftp_pkt_done(sf);
    return SSH_OK;
}

int
sftp_write(struct sftp *sf, const char *handle, unsigned long hlen,
           const struct sftp_u64 *off, const unsigned char *data,
           unsigned long len)
{
    struct sbuf b;
    unsigned long rid;
    int rc;

    if (len > SFTP_IO_MAX)
        return SSH_ERR;
    rid = sf->req_id;
    sftp_begin(sf, &b, SSH_FXP_WRITE);
    sb_string(&b, handle, hlen);
    sb_u64(&b, off);
    sb_string(&b, data, len);
    if (b.err)
        return SSH_ERR;
    rc = sftp_send_raw(sf, b.p, b.len);
    if (rc != SSH_OK)
        return rc;
    return sftp_status_ok(sf, rid, 0);
}

int
sftp_get(struct sftp *sf, const char *remote,
         int (*sink)(void *ctx, const unsigned char *p, unsigned long n),
         void *ctx, struct sftp_attrs *out_attrs)
{
    char handle[SFTP_HANDLE_MAX];
    unsigned long hlen, got;
    struct sftp_u64 off;
    struct sftp_attrs a;
    unsigned char buf[SFTP_IO_MAX];
    int rc;

    memset(&a, 0, sizeof(a));
    rc = sftp_stat(sf, remote, &a);
    if (rc != SSH_OK)
        return rc;
    if (out_attrs != NULL)
        *out_attrs = a;
    rc = sftp_open(sf, remote, SSH_FXF_READ, NULL, handle, &hlen);
    if (rc != SSH_OK)
        return rc;
    sftp_u64_from_ulong(&off, 0);
    for (;;) {
        rc = sftp_read(sf, handle, hlen, &off, SFTP_IO_MAX, buf, &got);
        if (rc == SSH_FX_EOF)
            break;
        if (rc != SSH_OK) {
            sftp_close(sf, handle, hlen);
            return rc;
        }
        if (got == 0)
            break;
        if (sink(ctx, buf, got) != 0) {
            sftp_close(sf, handle, hlen);
            return SSH_ERR;
        }
        sftp_u64_add(&off, got);
    }
    return sftp_close(sf, handle, hlen);
}

int
sftp_put(struct sftp *sf, const char *remote,
         int (*source)(void *ctx, unsigned char *p, unsigned long n,
                       unsigned long *got),
         void *ctx, const struct sftp_attrs *attrs)
{
    char handle[SFTP_HANDLE_MAX];
    unsigned long hlen, got;
    struct sftp_u64 off;
    struct sftp_attrs a;
    unsigned char buf[SFTP_IO_MAX];
    int rc;

    memset(&a, 0, sizeof(a));
    if (attrs != NULL)
        a = *attrs;
    rc = sftp_open(sf, remote,
        SSH_FXF_WRITE | SSH_FXF_CREAT | SSH_FXF_TRUNC, &a, handle, &hlen);
    if (rc != SSH_OK)
        return rc;
    sftp_u64_from_ulong(&off, 0);
    for (;;) {
        got = 0;
        rc = source(ctx, buf, SFTP_IO_MAX, &got);
        if (rc != 0) {
            sftp_close(sf, handle, hlen);
            return SSH_ERR;
        }
        if (got == 0)
            break;
        rc = sftp_write(sf, handle, hlen, &off, buf, got);
        if (rc != SSH_OK) {
            sftp_close(sf, handle, hlen);
            return rc;
        }
        sftp_u64_add(&off, got);
    }
    rc = sftp_close(sf, handle, hlen);
    if (rc == SSH_OK && attrs != NULL
            && (attrs->flags & (SSH_FILEXFER_ATTR_PERMISSIONS
                | SSH_FILEXFER_ATTR_ACMODTIME)))
        rc = sftp_setstat(sf, remote, attrs);
    return rc;
}
