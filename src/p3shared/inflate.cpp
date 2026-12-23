// Decompression of deflate and zlib streams (0x2e360-0x2f6ab). File name and the names of the functions that are not exported: ours, after zlib.
// The code follows inftrees.c, infblock.c, infcodes.c and inflate.c of zlib 1.1.3, which the authors of the engine rewrote for one state structure and
// error numbers of errno.h; huft_build and the tables are the text of zlib (docs/sources.md). This is an altered version of that library. Its notice:
/*
  Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.

  Jean-loup Gailly        Mark Adler
  jloup@gzip.org          madler@alumni.caltech.edu
*/
#define P3_API __declspec(dllexport)
#include <errno.h>
#include <string.h>
#include "p3/p3_zlib.h"
#include "p3/p3_containers.h"
#include "p3/if_mm.h"
#include "p3/p3_system.h"

#define MANY 1440  // entries for all tables of a block

#define exop word.what.Exop
#define bits word.what.Bits

// Order of the lengths of the codes for the code lengths
static const unsigned int border[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };  // in front of the other tables: 0x35ff0

/* Tables for deflate from PKZIP's appnote.txt. */
static const unsigned int cplens[31] = { /* Copy lengths for literal codes 257..285 */
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0};
        /* see note #13 above about 258 */
static const unsigned int cplext[31] = { /* Extra bits for literal codes 257..285 */
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 112, 112}; /* 112==invalid */
static const unsigned int cpdist[30] = { /* Copy offsets for distance codes 0..29 */
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
        8193, 12289, 16385, 24577};
static const unsigned int cpdext[30] = { /* Extra bits for distance codes */
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11,
        12, 12, 13, 13};

static unsigned int fixed_bl;
static unsigned int fixed_bd;
static z_huft_t *fixed_tl;
static z_huft_t *fixed_td;
static z_huft_t fixed_mem[544];

static int huft_build(unsigned int *, unsigned int, unsigned int, const unsigned int *, const unsigned int *, z_huft_t **, unsigned int *, z_huft_t *,
	unsigned int *, unsigned int *);

void z_inflate_global_init()
{
	int k;
	unsigned int f = 0;
	unsigned int c[288];
	unsigned int v[288];

	for (k = 0; k < 144; k++)
		c[k] = 8;
	for (; k < 256; k++)
		c[k] = 9;
	for (; k < 280; k++)
		c[k] = 7;
	for (; k < 288; k++)
		c[k] = 8;
	fixed_bl = 9;
	huft_build(c, 288, 257, cplens, cplext, &fixed_tl, &fixed_bl, fixed_mem, &f, v);
	for (k = 0; k < 30; k++)
		c[k] = 5;
	fixed_bd = 5;
	huft_build(c, 30, 0, cpdist, cpdext, &fixed_td, &fixed_bd, fixed_mem, &f, v);
}

void z_inflate_global_shutdown()
{
}

/* If BMAX needs to be larger than 16, then h and x[] should be uLong. */
#define BMAX 15         /* maximum bit length of any code */

static int huft_build(
unsigned int *b,        /* code lengths in bits (all assumed <= BMAX) */
unsigned int n,         /* number of codes (assumed <= 288) */
unsigned int s,         /* number of simple-valued codes (0..s-1) */
const unsigned int *d,  /* list of base values for non-simple codes */
const unsigned int *e,  /* list of extra bits for non-simple codes */
z_huft_t **t,           /* result: starting table */
unsigned int *m,        /* maximum lookup bits, returns actual */
z_huft_t *hp,           /* space for trees */
unsigned int *hn,       /* hufts used in space */
unsigned int *v)        /* working area: values in order of bit length */
/* Given a list of code lengths and a maximum table size, make a set of
   tables to decode that set of codes.  Return 0 on success, -EINVAL
   if the given code set is incomplete (the tables are still built in this
   case), -EINVAL if the input is invalid (an over-subscribed set of
   lengths), or -EINVAL if not enough memory. */
{

  unsigned int a;                       /* counter for codes of length k */
  unsigned int c[BMAX+1];               /* bit length count table */
  unsigned int f;                       /* i repeats in table every f entries */
  int g;                        /* maximum code length */
  int h;                        /* table level */
  register unsigned int i;              /* counter, current code */
  register unsigned int j;              /* counter */
  register int k;               /* number of bits in current code */
  int l;                        /* bits per table (returned in m) */
  unsigned int mask;                    /* (1 << w) - 1, to avoid cc -O bug on HP */
  register unsigned int *p;            /* pointer into c[], b[], or v[] */
  z_huft_t *q;              /* points to current table */
  z_huft_t r;      /* table entry for structure assignment */
  z_huft_t *u[BMAX];        /* table stack */
  register int w;               /* bits before this table == (l * h) */
  unsigned int x[BMAX+1];               /* bit offsets, then code stack */
  unsigned int *xp;                    /* pointer into x */
  int y;                        /* number of dummy codes added */
  unsigned int z;                       /* number of entries in current table */


  /* Generate counts for each bit length */
  p = c;
#define C0 *p++ = 0;
#define C2 C0 C0 C0 C0
#define C4 C2 C2 C2 C2
  C4                            /* clear c[]--assume BMAX+1 is 16 */
  p = b;  i = n;
  do {
    c[*p++]++;                  /* assume all entries <= BMAX */
  } while (--i);
  if (c[0] == n)                /* null input--all zero length codes */
  {
    *t = (z_huft_t *)NULL;
    *m = 0;
    return 0;
  }


  /* Find minimum and maximum length, bound *m by those */
  l = *m;
  for (j = 1; j <= BMAX; j++)
    if (c[j])
      break;
  k = j;                        /* minimum code length */
  if ((unsigned int)l < j)
    l = j;
  for (i = BMAX; i; i--)
    if (c[i])
      break;
  g = i;                        /* maximum code length */
  if ((unsigned int)l > i)
    l = i;
  *m = l;


  /* Adjust last length count to fill out codes, if needed */
  for (y = 1 << j; j < i; j++, y <<= 1)
    if ((y -= c[j]) < 0)
      return -EINVAL;
  if ((y -= c[i]) < 0)
    return -EINVAL;
  c[i] += y;


  /* Generate starting offsets into the value table for each length */
  x[1] = j = 0;
  p = c + 1;  xp = x + 2;
  while (--i) {                 /* note that i == g from above */
    *xp++ = (j += *p++);
  }


  /* Make a table of values in order of bit lengths */
  p = b;  i = 0;
  do {
    if ((j = *p++) != 0)
      v[x[j]++] = i;
  } while (++i < n);
  n = x[g];                     /* set n to length of v */


  /* Generate the Huffman codes and for each, make the table entries */
  x[0] = i = 0;                 /* first Huffman code is zero */
  p = v;                        /* grab values in bit order */
  h = -1;                       /* no tables yet--level -1 */
  w = -l;                       /* bits decoded == (l * h) */
  u[0] = (z_huft_t *)NULL;        /* just to keep compilers happy */
  q = (z_huft_t *)NULL;   /* ditto */
  z = 0;                        /* ditto */

  /* go through the bit lengths (k already is bits in shortest code) */
  for (; k <= g; k++)
  {
    a = c[k];
    while (a--)
    {
      /* here i is the Huffman code of length k bits for value *p */
      /* make tables up to required level */
      while (k > w + l)
      {
        h++;
        w += l;                 /* previous table always l bits */

        /* compute minimum size table less than or equal to l bits */
        z = g - w;
        z = z > (unsigned int)l ? l : z;        /* table size upper limit */
        if ((f = 1 << (j = k - w)) > a + 1)     /* try a k-w bit table */
        {                       /* too few codes for k-w bit table */
          f -= a + 1;           /* deduct codes from patterns left */
          xp = c + k;
          if (j < z)
            while (++j < z)     /* try smaller tables up to z bits */
            {
              if ((f <<= 1) <= *++xp)
                break;          /* enough codes to use up j bits */
              f -= *xp;         /* else deduct codes from patterns */
            }
        }
        z = 1 << j;             /* table entries for j-bit table */

        /* allocate new table */
        if (*hn + z > MANY)     /* (note: doesn't matter for fixed) */
          return -EINVAL;   /* not enough memory */
        u[h] = q = hp + *hn;
        *hn += z;

        /* connect to last table, if there is one */
        if (h)
        {
          x[h] = i;             /* save pattern for backing up */
          r.bits = (unsigned char)l;     /* bits to dump before this table */
          r.exop = (unsigned char)j;     /* bits in this table */
          j = i >> (w - l);
          r.base = (unsigned int)(q - u[h-1] - j);   /* offset to this table */
          u[h-1][j] = r;        /* connect to last table */
        }
        else
          *t = q;               /* first table is returned result */
      }

      /* set up table entry in r */
      r.bits = (unsigned char)(k - w);
      if (p >= v + n)
        r.exop = 128 + 64;      /* out of values--invalid code */
      else if (*p < s)
      {
        r.exop = (unsigned char)(*p < 256 ? 0 : 32 + 64);     /* 256 is end-of-block */
        r.base = *p++;          /* simple code is just the value */
      }
      else
      {
        r.exop = (unsigned char)(e[*p - s] + 16 + 64);/* non-simple--look up in lists */
        r.base = d[*p++ - s];
      }

      /* fill code-like entries with r */
      f = 1 << (k - w);
      for (j = i >> w; j < z; j += f)
        q[j] = r;

      /* backwards increment the k-bit code i */
      for (j = 1 << (k - 1); i & j; j >>= 1)
        i ^= j;
      i ^= j;

      /* backup over finished tables */
      mask = (1 << w) - 1;      /* needed on HP, cc -O bug */
      while ((i & mask) != x[h])
      {
        h--;                    /* don't need to update q */
        w -= l;
        mask = (1 << w) - 1;
      }
    }
  }


  /* Return -EINVAL if we were given an incomplete table */
  return y != 0 && g != 1 ? -EINVAL : 0;
}

#undef exop
#undef bits

#define NEEDBITS(n) \
	while (z->bits < (n)) { \
		if (z->avail_in == 0) \
			return -EAGAIN; \
		z->hold += *z->next_in++ << z->bits; \
		z->avail_in--; \
		z->bits += 8; \
	}
#define DUMPBITS(n) { \
	z->bits -= (n); \
	if ((n) == 32) \
		z->hold = 0; \
	else \
		z->hold >>= (n); \
}
#define BITMASK(n) ((1 << (n)) - 1)
// Failure with a message or check that is compiled out: the alignment of the common exit is left. Name ours.
#define Z_FAIL(err) { LIST_CHECK(); return (err); }

static int inflate_codes_new(z_inflate_state_t *, unsigned int, unsigned int, z_huft_t *, z_huft_t *);
static int inflate_codes(z_inflate_state_t *);
static int inflate_trees_bits(unsigned int *, unsigned int *, z_huft_t **, z_huft_t *);
static int inflate_trees_dynamic(unsigned int, unsigned int, unsigned int *, unsigned int *, unsigned int *, z_huft_t **, z_huft_t **, z_huft_t *);

int z_inflate_block(z_inflate_state_t *z)
{
	unsigned int n, t;
	int r;

	for (;;) {
		switch (z->block_mode) {
		case ZB_LENS:
			z->hold >>= z->bits & 7;  // to the next byte boundary
			z->bits &= ~7;
			NEEDBITS(32)
			if ((z->hold & 0xffff) != (~(z->hold >> 16) & 0xffff))
				goto bad;
			z->left = z->hold & 0xffff;
			DUMPBITS(16)
			DUMPBITS(16)
			z->mode = ZB_STORED;  // sic, not block_mode
		case ZB_STORED:
			n = z->left;
			r = 0;
			while (n > 0 && z->bits > 0) {
				if (z->avail_out == 0)
					return -ENOSPC;
				*z->next_out++ = (unsigned char)z->hold;
				z->avail_out--;
				n--;
				z->left--;
				DUMPBITS(8)
			}
			if (n > z->avail_in) {
				n = z->avail_in;
				r = -EAGAIN;
			}
			if (n > z->avail_out) {
				n = z->avail_out;
				r = -ENOSPC;
			}
			if (n > 0) {
				mm_memcpy(z->next_out, z->next_in, n);
				z->next_in += n;
				z->next_out += n;
				z->avail_in -= n;
				z->avail_out -= n;
			}
			if (r) {
				z->left -= n;
				return r;
			}
			z->block_mode = ZB_DONE;
			break;
		case ZB_FIXED:
			{
				unsigned int bl, bd;
				z_huft_t *tl, *td;

				bl = fixed_bl;
				bd = fixed_bd;
				tl = fixed_tl;
				td = fixed_td;
				z->block_mode = ZB_FIXED_CODES;
				inflate_codes_new(z, bl, bd, tl, td);
			}
			break;
		case ZB_DYNAMIC:
			z->block_mode = ZB_TABLE;
			break;
		default:
			V_ASSERT(0);  // condition ours
		case ZB_TYPE:
			NEEDBITS(3)
			z->last = z->hold;
			DUMPBITS(1)
			z->type = z->hold;
			DUMPBITS(2)
			z->block_mode = z->type + 1;
			break;
		case ZB_TABLE:
			NEEDBITS(14)
			z->table = t = z->hold & 0x3fff;
			z->blens = (unsigned int *)mem_sys_alloc((258 + (t & 0x1f) + ((t >> 5) & 0x1f)) * sizeof(unsigned int));
			DUMPBITS(14)
			z->index = 0;
			z->block_mode = ZB_BTREE;
		case ZB_BTREE:
			while (z->index < 4 + (z->table >> 10)) {
				NEEDBITS(3)
				z->blens[border[z->index++]] = z->hold & 7;
				DUMPBITS(3)
			}
			while (z->index < 19)
				z->blens[border[z->index++]] = 0;
			z->bb = 7;
			if (!z->hufts)
				z->hufts = (z_huft_t *)mem_sys_alloc(MANY * sizeof(z_huft_t));
			if (inflate_trees_bits(z->blens, &z->bb, &z->tb, z->hufts))
				return -EINVAL;
			z->index = 0;
			z->block_mode = ZB_DTREE;
		case ZB_DTREE:
			while (t = z->table, z->index < 258 + (t & 0x1f) + ((t >> 5) & 0x1f)) {
				z_huft_t *h;
				unsigned int i, j, c;

				t = z->bb;
				NEEDBITS(t)
				h = z->tb + (z->hold & BITMASK(t));
				t = h->word.what.Bits;
				c = h->base;
				if (c < 16) {
					DUMPBITS(t)
					z->blens[z->index++] = c;
				} else {  // c == 16..18
					i = c == 18 ? 7 : c - 14;
					j = c == 18 ? 11 : 3;
					NEEDBITS(t + i)
					DUMPBITS(t)
					j += z->hold & BITMASK(i);
					DUMPBITS(i)
					i = z->index;
					t = z->table;
					if (i + j > 258 + (t & 0x1f) + ((t >> 5) & 0x1f) || (c == 16 && i < 1))
						goto bad;
					c = c == 16 ? z->blens[i - 1] : 0;
					do {
						z->blens[i++] = c;
					} while (--j);
					z->index = i;
				}
			}
			z->tb = NULL;
			{
				unsigned int bl, bd;
				z_huft_t *tl, *td;

				bl = 9;  // must be <= 9 for lookahead assumptions
				bd = 6;  // must be <= 9 for lookahead assumptions
				t = z->table;
				if (inflate_trees_dynamic(257 + (t & 0x1f), 1 + ((t >> 5) & 0x1f), z->blens, &bl, &bd, &tl, &td, z->hufts))
					return -EINVAL;
				mem_sys_free(z->blens);
				z->blens = NULL;
				inflate_codes_new(z, bl, bd, tl, td);
			}
			z->block_mode = ZB_CODES;
		case ZB_FIXED_CODES:
		case ZB_CODES:
			r = inflate_codes(z);
			if (r)
				return r;
			z->block_mode = ZB_DONE;
		case ZB_DONE:
			z->block_mode = ZB_TYPE;
			return 0;
		case ZB_BAD:
		bad:  // the jumps of the original share this exit; plain returns are merged with an earlier one
			return -EINVAL;
		}
	}
}

static int inflate_codes_new(z_inflate_state_t *z, unsigned int bl, unsigned int bd, z_huft_t *tl, z_huft_t *td)
{
	z->lbits = bl;
	z->dbits = bd;
	z->ltree = tl;
	z->dtree = td;
	z->code_mode = ZC_START;
	return 0;
}

static int inflate_codes(z_inflate_state_t *z)
{
	unsigned int j, e;
	z_huft_t *t;

	for (;;) {
		switch (z->code_mode) {
		case ZC_START:
			z->need = z->lbits;
			z->tree = z->ltree;
			z->code_mode = ZC_LEN;
		case ZC_LEN:  // get length/literal/eob next
			j = z->need;
			NEEDBITS(j)
			t = z->tree + (z->hold & BITMASK(j));
			DUMPBITS(t->word.what.Bits)
			e = t->word.what.Exop;
			if (e == 0) {  // literal
				z->lit = t->base;
				z->code_mode = ZC_LIT;
				break;
			}
			if (e & 16) {  // length
				z->get = e & 15;
				z->len = t->base;
				z->code_mode = ZC_LENEXT;
				break;
			}
			if ((e & 64) == 0) {  // next table
				z->need = e;
				z->tree = t + t->base;
				break;
			}
			if (e & 32) {  // end of block
				z->code_mode = ZC_END;
				break;
			}
			z->code_mode = ZC_BADCODE;  // invalid code
			return -EINVAL;
		case ZC_LENEXT:  // getting length extra (have base)
			j = z->get;
			NEEDBITS(j)
			z->len += z->hold & BITMASK(j);
			DUMPBITS(j)
			z->need = z->dbits;
			z->tree = z->dtree;
			z->code_mode = ZC_DIST;
		case ZC_DIST:  // get distance next
			j = z->need;
			NEEDBITS(j)
			t = z->tree + (z->hold & BITMASK(j));
			DUMPBITS(t->word.what.Bits)
			e = t->word.what.Exop;
			if (e & 16) {  // distance
				z->get = e & 15;
				z->dist = t->base;
				z->code_mode = ZC_DISTEXT;
				break;
			}
			if ((e & 64) == 0) {  // next table
				z->need = e;
				z->tree = t + t->base;
				break;
			}
			z->code_mode = ZC_BADCODE;  // invalid code
			return -EINVAL;
		case ZC_DISTEXT:  // getting distance extra
			j = z->get;
			NEEDBITS(j)
			z->dist += z->hold & BITMASK(j);
			DUMPBITS(j)
			z->code_mode = ZC_COPY;
		case ZC_COPY:  // copying bytes in window, waiting for space
			while (z->len > 0) {
				int r = 0;
				unsigned int n = z->len;
				unsigned char *to = z->next_out;
				unsigned char *from = to - z->dist;

				if (from < z->window) {
					z->code_mode = ZC_BADCODE;
					return -EINVAL;
				}
				if (n > z->dist)
					n = z->dist;
				if (n > z->avail_out) {
					n = z->avail_out;
					r = -ENOSPC;
				}
				memcpy(to, from, n);
				to += n;
				z->next_out = to;
				z->avail_out -= n;
				z->len -= n;
				if (r)
					return r;
			}
			z->code_mode = ZC_START;
			break;
		case ZC_LIT:  // got literal, waiting for output space
			if (z->avail_out == 0)
				return -ENOSPC;
			*z->next_out++ = (unsigned char)z->lit;
			z->avail_out--;
			z->code_mode = ZC_START;
			break;
		case ZC_END:
			return 0;
		case ZC_BADCODE:  // got error
			return -EINVAL;
		default:
			return 0;
		}
	}
}

static int inflate_trees_bits(unsigned int *c, unsigned int *bb, z_huft_t **tb, z_huft_t *hp)
{
	int r;
	unsigned int hn = 0;  // hufts used in space
	unsigned int v[19];  // work area for huft_build

	r = huft_build(c, 19, 19, NULL, NULL, tb, bb, hp, &hn, v);
	if (r != 0 || *bb == 0)
		return -EINVAL;
	return 0;
}

static int inflate_trees_dynamic(unsigned int nl, unsigned int nd, unsigned int *c, unsigned int *bl, unsigned int *bd, z_huft_t **tl, z_huft_t **td,
	z_huft_t *hp)
{
	int r;
	unsigned int hn = 0;  // hufts used in space
	unsigned int v[288];  // work area for huft_build

	// build literal/length tree
	r = huft_build(c, nl, 257, cplens, cplext, tl, bl, hp, &hn, v);
	if (r != 0 || *bl == 0)
		return r;
	// build distance tree
	r = huft_build(c + nl, nd, 0, cpdist, cpdext, td, bd, hp, &hn, v);
	if (r != 0 || (*bd == 0 && nl > 257))
		return r;
	return 0;
}

void z_inflate_zlib_init(z_inflate_state_t *z)
{
	z->hold = 0;
	z->bits = 0;
	z->last = 0;
	z->wbits = 15;
	z->mode = ZM_METHOD;
	z->block_mode = 12;  // set to ZB_TYPE before the first block
	z->hufts = NULL;
}

void z_inflate_block_init(z_inflate_state_t *z)
{
	z->hold = 0;
	z->bits = 0;
	z->last = 0;
	z->wbits = 15;
	z->mode = ZM_RAW;
	z->block_mode = ZB_TYPE;
	z->hufts = NULL;
}

void z_inflate_destroy(z_inflate_state_t *z)
{
	if (z->mode == ZM_BLOCK && z->block_mode >= ZB_BTREE && z->block_mode <= ZB_DTREE)
		mem_sys_free(z->blens);
	if (z->hufts)
		mem_sys_free(z->hufts);
}

inline unsigned long get_be32(const unsigned char *p)  // name ours
{
	unsigned long v = p[0];
	v = (v << 8) + p[1];
	v = (v << 8) + p[2];
	v = (v << 8) + p[3];
	return v;
}

int z_inflate(z_inflate_state_t *z, unsigned long *adler)
{
	int err;

	for (;;) {
		switch (z->mode) {
		case ZM_METHOD:
			NEEDBITS(8)
			z->method = (unsigned char)z->hold;
			if ((z->method & 15) != 8 || ((z->hold >> 4) & 15) + 8 > z->wbits)
				Z_FAIL(-EINVAL);
			DUMPBITS(8)
			z->mode = ZM_FLAG;
		case ZM_FLAG:
			NEEDBITS(8)
			if (((z->method << 8) + (unsigned char)z->hold) % 31)
				Z_FAIL(-EINVAL);
			if (z->hold & 0x20)
				Z_FAIL(-EINVAL);
			DUMPBITS(8)
			z->mode = ZM_BLOCK_START;
		case ZM_BLOCK_START:
			z->block_mode = 0;
			z->mode = ZM_BLOCK;
		case ZM_BLOCK:
			err = z_inflate_block(z);
			if (err)
				return err;
			if (!(z->last)) {
				z->mode = ZM_BLOCK_START;
				break;
			}
			z->mode = ZM_CHECK;
		case ZM_CHECK:
			z->hold >>= z->bits & 7;  // to the next byte boundary
			z->bits &= ~7;
			if (z->avail_in < 4)
				return -EAGAIN;
			*adler = get_be32(z->next_in);
			z->next_in += 4;
			z->avail_in -= 4;
		default:
			LIST_CHECK();
			return 0;
		}
	}
}
