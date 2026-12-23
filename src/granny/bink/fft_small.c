/* granny.dll 0x42710-0x42ec0: the last functions of the transform of fft.c (the butterflies of 8 and 4 points and the split of the transform of real data).
   The original unit is the one of fft.c; the split into files is ours, as are all names. */

void transform_8(float *a, float *w)
{
	float wn4r, x0r, x0i, x1r, x1i, x2r, x2i, x3r, x3i;
	float y0r, y0i, y1r, y1i, y2r, y2i, y3r, y3i, y4r, y4i, y5r, y5i, y6r, y6i, y7r, y7i;

	wn4r = w[1];
	x0r = a[0] + a[8];
	x0i = a[1] + a[9];
	x1r = a[0] - a[8];
	x1i = a[1] - a[9];
	x2r = a[4] + a[12];
	x2i = a[5] + a[13];
	x3r = a[4] - a[12];
	x3i = a[5] - a[13];
	y0r = x0r + x2r;
	y0i = x0i + x2i;
	y2r = x0r - x2r;
	y2i = x0i - x2i;
	y4r = x1r - x3i;
	y4i = x1i + x3r;
	y6r = x1r + x3i;
	y6i = x1i - x3r;
	x0r = a[2] + a[10];
	x0i = a[3] + a[11];
	x1r = a[2] - a[10];
	x1i = a[3] - a[11];
	x2r = a[6] + a[14];
	x2i = a[7] + a[15];
	x3r = a[6] - a[14];
	x3i = a[7] - a[15];
	y1r = x0r + x2r;
	y1i = x0i + x2i;
	y3r = x0r - x2r;
	y3i = x0i - x2i;
	x0r = x1r - x3i;
	x0i = x1i + x3r;
	x2r = x1r + x3i;
	x2i = x1i - x3r;
	y5r = wn4r * (x0r - x0i);
	y5i = wn4r * (x0r + x0i);
	y7r = wn4r * (x2r - x2i);
	y7i = wn4r * (x2r + x2i);
	a[8] = y4r + y5r;
	a[9] = y4i + y5i;
	a[10] = y4r - y5r;
	a[11] = y4i - y5i;
	a[12] = y6r - y7i;
	a[13] = y6i + y7r;
	a[14] = y6r + y7i;
	a[15] = y6i - y7r;
	a[0] = y0r + y1r;
	a[1] = y0i + y1i;
	a[2] = y0r - y1r;
	a[3] = y0i - y1i;
	a[4] = y2r - y3i;
	a[5] = y2i + y3r;
	a[6] = y2r + y3i;
	a[7] = y2i - y3r;
}

void transform_8_2(float *a, float *w)
{
	float wn4r, wk1r, wk1i, x0r, x0i, x1r, x1i;
	float y0r, y0i, y1r, y1i, y2r, y2i, y3r, y3i, y4r, y4i, y5r, y5i, y6r, y6i, y7r, y7i;

	wn4r = w[1];
	wk1r = w[4];
	wk1i = w[5];
	y0r = a[0] - a[9];
	y0i = a[1] + a[8];
	y4r = a[0] + a[9];
	y4i = a[1] - a[8];
	x0r = a[4] - a[13];
	x0i = a[5] + a[12];
	y2r = wn4r * (x0r - x0i);
	y2i = wn4r * (x0i + x0r);
	x0r = a[4] + a[13];
	x0i = a[5] - a[12];
	y6r = wn4r * (x0r - x0i);
	y6i = wn4r * (x0i + x0r);
	x0r = a[2] - a[11];
	x0i = a[3] + a[10];
	y1r = wk1r * x0r - wk1i * x0i;
	y1i = wk1r * x0i + wk1i * x0r;
	x0r = a[2] + a[11];
	x0i = a[3] - a[10];
	y5r = wk1i * x0r - wk1r * x0i;
	y5i = wk1i * x0i + wk1r * x0r;
	x0r = a[6] - a[15];
	x0i = a[7] + a[14];
	y3r = wk1i * x0r - wk1r * x0i;
	y3i = wk1i * x0i + wk1r * x0r;
	x0r = a[6] + a[15];
	x0i = a[7] - a[14];
	y7r = wk1r * x0r - wk1i * x0i;
	y7i = wk1r * x0i + wk1i * x0r;
	x0r = y0r + y2r;
	x0i = y0i + y2i;
	x1r = y1r + y3r;
	x1i = y1i + y3i;
	a[0] = x0r + x1r;
	a[1] = x0i + x1i;
	a[2] = x0r - x1r;
	a[3] = x0i - x1i;
	x0r = y0r - y2r;
	x0i = y0i - y2i;
	x1r = y1r - y3r;
	x1i = y1i - y3i;
	a[4] = x0r - x1i;
	a[5] = x0i + x1r;
	a[6] = x0r + x1i;
	a[7] = x0i - x1r;
	x0r = y4r - y6i;
	x0i = y4i + y6r;
	x1r = y5r - y7r;
	x1i = y5i - y7i;
	a[8] = x0r + x1r;
	a[9] = x0i + x1i;
	a[10] = x0r - x1r;
	a[11] = x0i - x1i;
	x0r = y4r + y6i;
	x0i = y4i - y6r;
	x1r = y5r + y7r;
	x1i = y5i + y7i;
	a[12] = x0r - x1i;
	a[13] = x0i + x1r;
	a[14] = x0r + x1i;
	a[15] = x0i - x1r;
}

void forward_4(float *a)
{
	float x0r, x0i, x1r, x1i, x2r, x2i, x3r, x3i;

	x0r = a[0] + a[4];
	x0i = a[1] + a[5];
	x1r = a[0] - a[4];
	x1i = a[1] - a[5];
	x2r = a[2] + a[6];
	x2i = a[3] + a[7];
	x3r = a[2] - a[6];
	x3i = a[3] - a[7];
	a[0] = x0r + x2r;
	a[1] = x0i + x2i;
	a[4] = x0r - x2r;
	a[5] = x0i - x2i;
	a[2] = x1r - x3i;
	a[3] = x1i + x3r;
	a[6] = x1r + x3i;
	a[7] = x1i - x3r;
}

void backward_4(float *a)
{
	float x0r, x0i, x1r, x1i, x2r, x2i, x3r, x3i;

	x0r = a[0] + a[4];
	x0i = a[1] + a[5];
	x1r = a[0] - a[4];
	x1i = a[1] - a[5];
	x2r = a[2] + a[6];
	x2i = a[3] + a[7];
	x3r = a[2] - a[6];
	x3i = a[3] - a[7];
	a[0] = x0r + x2r;
	a[1] = x0i + x2i;
	a[4] = x0r - x2r;
	a[5] = x0i - x2i;
	a[2] = x1r + x3i;
	a[3] = x1i - x3r;
	a[6] = x1r - x3i;
	a[7] = x1i + x3r;
}

void transform_2(float *a)
{
	float x0r, x0i;

	x0r = a[0] - a[2];
	x0i = a[1] - a[3];
	a[0] += a[2];
	a[1] += a[3];
	a[2] = x0r;
	a[3] = x0i;
}

void forward_real(int n, float *a, int nc, float *c)
{
	int j, k, kk, ks, m;
	float wkr, wki, xr, xi, yr, yi;

	m = n >> 1;
	ks = 2 * nc / m;
	kk = 0;
	for (j = 2; j < m; j += 2) {
		k = n - j;
		kk += ks;
		wkr = 0.5f - c[nc - kk];
		wki = c[kk];
		xr = a[j] - a[k];
		xi = a[j + 1] + a[k + 1];
		yr = wkr * xr - wki * xi;
		yi = wkr * xi + wki * xr;
		a[j] -= yr;
		a[j + 1] -= yi;
		a[k] += yr;
		a[k + 1] -= yi;
	}
}

void backward_real(int n, float *a, int nc, float *c)
{
	int j, k, kk, ks, m;
	float wkr, wki, xr, xi, yr, yi;

	m = n >> 1;
	ks = 2 * nc / m;
	kk = 0;
	for (j = 2; j < m; j += 2) {
		k = n - j;
		kk += ks;
		wkr = 0.5f - c[nc - kk];
		wki = c[kk];
		xr = a[j] - a[k];
		xi = a[j + 1] + a[k + 1];
		yr = wkr * xr + wki * xi;
		yi = wkr * xi - wki * xr;
		a[j] -= yr;
		a[j + 1] -= yi;
		a[k] += yr;
		a[k + 1] -= yi;
	}
}
