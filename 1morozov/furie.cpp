//#define _USE_MATH_DEFINES
//#include <cmath>
//#include <complex>
//#include <vector>
//
//using namespace std;
//
//void FFT1D(vector<complex<double>>& a, bool invert)
//{
//    int n = a.size();
//    if (n == 1) return;
//
//    vector<complex<double>> a0(n / 2), a1(n / 2);
//    for (int i = 0; 2 * i < n; i++) {
//        a0[i] = a[i * 2];
//        a1[i] = a[i * 2 + 1];
//    }
//    FFT1D(a0, invert);
//    FFT1D(a1, invert);
//
//    double ang = 2 * M_PI / n * (invert ? -1 : 1);
//    complex<double> w(1), wn(cos(ang), sin(ang));
//    for (int i = 0; 2 * i < n; i++) {
//        a[i] = a0[i] + w * a1[i];
//        a[i + n / 2] = a0[i] - w * a1[i];
//        if (invert) {
//            a[i] /= 2;
//            a[i + n / 2] /= 2;
//        }
//        w *= wn;
//    }
//}
//void FFT2D(vector<vector<complex<double>>>& data, bool invert)
//{
//    int h = data.size();
//    int w = data[0].size();
//
//    // FFT по строкам
//    for (int y = 0; y < h; y++)
//        FFT1D(data[y], invert);
//
//    // FFT по столбцам
//    for (int x = 0; x < w; x++) {
//        vector<complex<double>> col(h);
//        for (int y = 0; y < h; y++) col[y] = data[y][x];
//        FFT1D(col, invert);
//        for (int y = 0; y < h; y++) data[y][x] = col[y];
//    }
//}
