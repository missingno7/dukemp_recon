/* granny.dll 0x3e810-0x42e00: a Fourier transform of real data (split radix), used by the audio of the Bink decoder. All names are ours.
   The shape of the code is that of a well-known free FFT package (identification: HYPOTHESIS). */
#include <math.h>

void make_twiddles(int count, int *ip, float *w);                     /* 0x3e950 */
void make_cosines(int count, int *ip, float *c);                      /* 0x3eab0 */
void forward_complex(int n, float *a, int *ip, int nw, float *w);    /* 0x3eb40 */
void backward_complex(int n, float *a, int *ip, int nw, float *w);   /* 0x3ec70 */
void reorder(int n, int *ip, float *a);                               /* 0x3eda0 */
void reorder_conjugate(int n, int *ip, float *a);                     /* 0x3f070 */
void reorder_16(float *a);                                            /* 0x3f380 */
void reorder_16_conjugate(float *a);                                  /* 0x3f470 */
void reorder_8(float *a);                                             /* 0x3f5b0 */
void reorder_8_conjugate(float *a);                                   /* 0x3f610 */
void forward_first(int n, float *a, float *w);                        /* 0x3f6a0 */
void backward_first(int n, float *a, float *w);                       /* 0x3ffa0 */
void transform_recursive(int n, float *a, int nw, float *w);          /* 0x408b0 */
void transform_recursive_2(int n, float *a, int nw, float *w);        /* 0x40950 */
void transform_tree(int n, float *a, int nw, float *w);               /* 0x409f0 */
void transform_leaves(int n, float *a, int nw, float *w);             /* 0x418d0 */
void transform_16(float *a, float *w);                                /* 0x41a10 */
void transform_8(float *a, float *w);                                 /* 0x42710 */
void forward_4(float *a);                                             /* 0x42bb0 */
void backward_4(float *a);                                            /* 0x42c60 */
void transform_2(float *a);                                           /* 0x42d10 */
void forward_real(int n, float *a, int nc, float *c);                 /* 0x42d40 */
void backward_real(int n, float *a, int nc, float *c);                /* 0x42e00 */

void real_transform(int n, int direction, float *a, int *ip, float *w)
{
	int nw, nc;
	float difference;

	nw = ip[0];
	if (n > nw << 2) {
		nw = n >> 2;
		make_twiddles(nw, ip, w);
	}
	nc = ip[1];
	if (n > nc << 2) {
		nc = n >> 2;
		make_cosines(nc, ip, w + nw);
	}
	if (direction >= 0) {
		if (n > 4) {
			forward_complex(n, a, ip + 2, nw, w);
			forward_real(n, a, nc, w + nw);
		} else if (n == 4) {
			forward_complex(n, a, ip + 2, nw, w);
		}
		difference = a[0] - a[1];
		a[0] += a[1];
		a[1] = difference;
	} else {
		a[1] = 0.5f * (a[0] - a[1]);
		a[0] -= a[1];
		if (n > 4) {
			backward_real(n, a, nc, w + nw);
			backward_complex(n, a, ip + 2, nw, w);
		} else if (n == 4) {
			backward_complex(n, a, ip + 2, nw, w);
		}
	}
}

/* Near: 10 bytes, one register. */
void make_twiddles(int count, int *ip, float *w)
{
	int j, half, first, next;
	float delta, middle, x1, x3, y1, y3;

	ip[0] = count;
	ip[1] = 1;
	if (count > 2) {
		half = count >> 1;
		delta = atan(1.0) / half;
		middle = (float)cos(delta * half);
		w[0] = 1;
		w[1] = middle;
		if (half >= 4) {
			w[2] = (float)(0.5 / cos(delta * 2));
			w[3] = (float)(0.5 / cos(delta * 6));
		}
		for (j = 4; j < half; j += 4) {
			w[j] = (float)cos(delta * j);
			w[j + 1] = (float)sin(delta * j);
			w[j + 2] = (float)cos(3 * delta * j);
			w[j + 3] = (float)sin(3 * delta * j);
		}
		first = 0;
		while (half > 2) {
			next = first + half;
			half >>= 1;
			w[next] = 1;
			w[next + 1] = middle;
			if (half >= 4) {
				x1 = w[first + 4];
				x3 = w[first + 6];
				w[next + 2] = 0.5f / x1;
				w[next + 3] = 0.5f / x3;
				for (j = 4; j < half; j += 4) {
					x1 = w[first + 2 * j];
					y1 = w[first + 2 * j + 1];
					x3 = w[first + 2 * j + 2];
					y3 = w[first + 2 * j + 3];
					w[next + j] = x1;
					w[next + j + 1] = y1;
					w[next + j + 2] = x3;
					w[next + j + 3] = y3;
				}
			}
			first = next;
		}
	}
}

void make_cosines(int count, int *ip, float *c)
{
	int j, half;
	float delta;

	ip[1] = count;
	if (count > 1) {
		half = count >> 1;
		delta = atan(1.0) / half;
		c[0] = (float)cos(delta * half);
		c[half] = 0.5f * c[0];
		for (j = 1; j < half; j++) {
			c[j] = (float)(0.5 * cos(delta * j));
			c[count - j] = (float)(0.5 * sin(delta * j));
		}
	}
}

void forward_complex(int n, float *a, int *ip, int nw, float *w)
{
	int m;

	if (n > 32) {
		m = n >> 2;
		forward_first(n, a, w + (nw - m));
		if (n > 512) {
			transform_recursive(m, a, nw, w);
			transform_recursive_2(m, a + m, nw, w);
			transform_recursive(m, a + 2 * m, nw, w);
			transform_recursive(m, a + 3 * m, nw, w);
		} else if (m > 32) {
			transform_tree(n, a, nw, w);
		} else {
			transform_leaves(n, a, nw, w);
		}
		reorder(n, ip, a);
	} else if (n > 8) {
		if (n == 32) {
			transform_16(a, w + nw - 8);
			reorder_16(a);
		} else {
			transform_8(a, w);
			reorder_8(a);
		}
	} else if (n == 8) {
		forward_4(a);
	} else if (n == 4) {
		transform_2(a);
	}
}

void backward_complex(int n, float *a, int *ip, int nw, float *w)
{
	int m;

	if (n > 32) {
		m = n >> 2;
		backward_first(n, a, w + (nw - m));
		if (n > 512) {
			transform_recursive(m, a, nw, w);
			transform_recursive_2(m, a + m, nw, w);
			transform_recursive(m, a + 2 * m, nw, w);
			transform_recursive(m, a + 3 * m, nw, w);
		} else if (m > 32) {
			transform_tree(n, a, nw, w);
		} else {
			transform_leaves(n, a, nw, w);
		}
		reorder_conjugate(n, ip, a);
	} else if (n > 8) {
		if (n == 32) {
			transform_16(a, w + nw - 8);
			reorder_16_conjugate(a);
		} else {
			transform_8(a, w);
			reorder_8_conjugate(a);
		}
	} else if (n == 8) {
		backward_4(a);
	} else if (n == 4) {
		transform_2(a);
	}
}

/* Near: 72 bytes shorter, one loop variable is kept in a register. */
void reorder(int n, int *ip, float *a)
{
	int j, j1, k, k1, l, m, m2;
	float xr, xi, yr, yi;

	ip[0] = 0;
	l = n;
	m = 1;
	while ((m << 3) < l) {
		l >>= 1;
		for (j = 0; j < m; j++) {
			ip[m + j] = ip[j] + l;
		}
		m <<= 1;
	}
	m2 = 2 * m;
	if ((m << 3) == l) {
		for (k = 0; k < m; k++) {
			for (j = 0; j < k; j++) {
				j1 = 2 * j + ip[k];
				k1 = 2 * k + ip[j];
				xr = a[j1];
				xi = a[j1 + 1];
				yr = a[k1];
				yi = a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 += 2 * m2;
				xr = a[j1];
				xi = a[j1 + 1];
				yr = a[k1];
				yi = a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 -= m2;
				xr = a[j1];
				xi = a[j1 + 1];
				yr = a[k1];
				yi = a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 += 2 * m2;
				xr = a[j1];
				xi = a[j1 + 1];
				yr = a[k1];
				yi = a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
			}
			j1 = 2 * k + m2 + ip[k];
			k1 = j1 + m2;
			xr = a[j1];
			xi = a[j1 + 1];
			yr = a[k1];
			yi = a[k1 + 1];
			a[j1] = yr;
			a[j1 + 1] = yi;
			a[k1] = xr;
			a[k1 + 1] = xi;
		}
	} else {
		for (k = 1; k < m; k++) {
			for (j = 0; j < k; j++) {
				j1 = 2 * j + ip[k];
				k1 = 2 * k + ip[j];
				xr = a[j1];
				xi = a[j1 + 1];
				yr = a[k1];
				yi = a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 += m2;
				xr = a[j1];
				xi = a[j1 + 1];
				yr = a[k1];
				yi = a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
			}
		}
	}
}

/* Near: 44 bytes shorter, as reorder. */
void reorder_conjugate(int n, int *ip, float *a)
{
	int j, j1, k, k1, l, m, m2;
	float xr, xi, yr, yi;

	ip[0] = 0;
	l = n;
	m = 1;
	while ((m << 3) < l) {
		l >>= 1;
		for (j = 0; j < m; j++) {
			ip[m + j] = ip[j] + l;
		}
		m <<= 1;
	}
	m2 = 2 * m;
	if ((m << 3) == l) {
		for (k = 0; k < m; k++) {
			for (j = 0; j < k; j++) {
				j1 = 2 * j + ip[k];
				k1 = 2 * k + ip[j];
				xr = a[j1];
				xi = -a[j1 + 1];
				yr = a[k1];
				yi = -a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 += 2 * m2;
				xr = a[j1];
				xi = -a[j1 + 1];
				yr = a[k1];
				yi = -a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 -= m2;
				xr = a[j1];
				xi = -a[j1 + 1];
				yr = a[k1];
				yi = -a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 += 2 * m2;
				xr = a[j1];
				xi = -a[j1 + 1];
				yr = a[k1];
				yi = -a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
			}
			k1 = 2 * k + ip[k];
			a[k1 + 1] = -a[k1 + 1];
			j1 = k1 + m2;
			k1 = j1 + m2;
			xr = a[j1];
			xi = -a[j1 + 1];
			yr = a[k1];
			yi = -a[k1 + 1];
			a[j1] = yr;
			a[j1 + 1] = yi;
			a[k1] = xr;
			a[k1 + 1] = xi;
			k1 += m2;
			a[k1 + 1] = -a[k1 + 1];
		}
	} else {
		a[1] = -a[1];
		a[m2 + 1] = -a[m2 + 1];
		for (k = 1; k < m; k++) {
			for (j = 0; j < k; j++) {
				j1 = 2 * j + ip[k];
				k1 = 2 * k + ip[j];
				xr = a[j1];
				xi = -a[j1 + 1];
				yr = a[k1];
				yi = -a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
				j1 += m2;
				k1 += m2;
				xr = a[j1];
				xi = -a[j1 + 1];
				yr = a[k1];
				yi = -a[k1 + 1];
				a[j1] = yr;
				a[j1 + 1] = yi;
				a[k1] = xr;
				a[k1 + 1] = xi;
			}
			k1 = 2 * k + ip[k];
			a[k1 + 1] = -a[k1 + 1];
			a[k1 + m2 + 1] = -a[k1 + m2 + 1];
		}
	}
}
