#pragma once
#define _USE_MATH_DEFINES
#include <cmath>
#include <vector>
#include <complex>
#include <random>
#include <ctime>
#include <algorithm>

namespace My1morozov {

    using namespace System;
    using namespace System::ComponentModel;
    using namespace System::Collections;
    using namespace System::Windows::Forms;
    using namespace System::Data;
    using namespace System::Drawing;

    // ===== FFT 1D =====
    void FFT1D(std::vector<std::complex<double>>& a, bool invert) {
        int n = a.size();
        for (int i = 1, j = 0; i < n; i++) {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(a[i], a[j]);
        }
        for (int len = 2; len <= n; len <<= 1) {
            double ang = 2 * M_PI / len * (invert ? -1 : 1);
            std::complex<double> wlen(cos(ang), sin(ang));
            for (int i = 0; i < n; i += len) {
                std::complex<double> w(1);
                for (int j = 0; j < len / 2; j++) {
                    auto u = a[i + j];
                    auto v = a[i + j + len / 2] * w;
                    a[i + j] = u + v;
                    a[i + j + len / 2] = u - v;
                    w *= wlen;
                }
            }
        }
        if (invert) for (auto& x : a) x /= n;
    }

    // ===== FFT 2D =====
    void FFT2D(std::vector<std::vector<std::complex<double>>>& data, bool invert) {
        int h = data.size();
        int w = data[0].size();

        for (int y = 0; y < h; y++) FFT1D(data[y], invert);

        for (int x = 0; x < w; x++) {
            std::vector<std::complex<double>> col(h);
            for (int y = 0; y < h; y++) col[y] = data[y][x];
            FFT1D(col, invert);
            for (int y = 0; y < h; y++) data[y][x] = col[y];
        }
    }

    // ===== MyForm =====
    public ref class MyForm : public System::Windows::Forms::Form
    {
    public:
        MyForm(void)
        {
            InitializeComponent();
            DrawAll();
        }

    protected:
        ~MyForm()
        {
            if (components) delete components;
        }

    private:
        System::Windows::Forms::PictureBox^ pictureBoxOriginal;
        System::Windows::Forms::PictureBox^ pictureBoxNoisy;
        System::Windows::Forms::PictureBox^ pictureBoxSpectrum;
        System::Windows::Forms::PictureBox^ pictureBoxFiltered;

        System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
        void InitializeComponent(void)
        {
            this->pictureBoxOriginal = (gcnew System::Windows::Forms::PictureBox());
            this->pictureBoxNoisy = (gcnew System::Windows::Forms::PictureBox());
            this->pictureBoxSpectrum = (gcnew System::Windows::Forms::PictureBox());
            this->pictureBoxFiltered = (gcnew System::Windows::Forms::PictureBox());

            this->SuspendLayout();

            // pictureBoxOriginal
            this->pictureBoxOriginal->Location = System::Drawing::Point(12, 12);
            this->pictureBoxOriginal->Size = System::Drawing::Size(400, 400);
            this->pictureBoxOriginal->TabStop = false;

            // pictureBoxNoisy
            this->pictureBoxNoisy->Location = System::Drawing::Point(418, 12);
            this->pictureBoxNoisy->Size = System::Drawing::Size(400, 400);
            this->pictureBoxNoisy->TabStop = false;

            // pictureBoxSpectrum
            this->pictureBoxSpectrum->Location = System::Drawing::Point(12, 418);
            this->pictureBoxSpectrum->Size = System::Drawing::Size(400, 400);
            this->pictureBoxSpectrum->TabStop = false;

            // pictureBoxFiltered
            this->pictureBoxFiltered->Location = System::Drawing::Point(418, 418);
            this->pictureBoxFiltered->Size = System::Drawing::Size(400, 400);
            this->pictureBoxFiltered->TabStop = false;

            // MyForm
            this->ClientSize = System::Drawing::Size(830, 830);
            this->Controls->Add(this->pictureBoxOriginal);
            this->Controls->Add(this->pictureBoxNoisy);
            this->Controls->Add(this->pictureBoxSpectrum);
            this->Controls->Add(this->pictureBoxFiltered);
            this->Text = L"Gaussian FFT Spectrum";

            this->ResumeLayout(false);
        }
#pragma endregion

    private:

        void NormalizeImage(const std::vector<std::vector<double>>& img, Bitmap^ bmp) {
            int h = img.size();
            int w = img[0].size();
            double mn = 1e9, mx = -1e9;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    mn = std::min(mn, img[y][x]);
                    mx = std::max(mx, img[y][x]);
                }
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    int c = (int)(255.0 * (img[y][x] - mn) / (mx - mn + 1e-9));
                    c = Math::Max(0, Math::Min(255, c));
                    bmp->SetPixel(x, y, Color::FromArgb(c, c, c));
                }
        }

        void DrawSpectrum(const std::vector<std::vector<std::complex<double>>>& data, Bitmap^ bmp) {
            int h = data.size();
            int w = data[0].size();
            std::vector<std::vector<double>> mag(h, std::vector<double>(w));
            double maxv = 0.0;

            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    double v = std::abs(data[y][x]);
                    mag[y][x] = v;
                    maxv = std::max(maxv, v);
                }

            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    int cx = (x + w / 2) % w;
                    int cy = (y + h / 2) % h;
                    double val = log(1 + mag[y][x]);
                    double vmax = log(1 + maxv);
                    int c = (int)(255.0 * val / vmax);
                    bmp->SetPixel(cx, cy, Color::FromArgb(c, c, c));
                }
            }
        }

        Bitmap^ ApplyLowPassAndIFFT(std::vector<std::vector<std::complex<double>>> freq, double radius) {
            int h = freq.size();
            int w = freq[0].size();

            // fftshift
            {
                std::vector<std::vector<std::complex<double>>> tmp(h, std::vector<std::complex<double>>(w));
                int hh = h / 2, ww = w / 2;
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x)
                        tmp[y][x] = freq[(y + hh) % h][(x + ww) % w];
                freq.swap(tmp);
            }

            // low-pass маска
            int cx = w / 2, cy = h / 2;
            double r2 = radius * radius;
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    int dx = x - cx;
                    int dy = y - cy;
                    if (dx * dx + dy * dy > r2) freq[y][x] = { 0.0, 0.0 };
                }

            // обратный fftshift
            {
                std::vector<std::vector<std::complex<double>>> tmp(h, std::vector<std::complex<double>>(w));
                int hh = h / 2, ww = w / 2;
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x)
                        tmp[y][x] = freq[(y + hh) % h][(x + ww) % w];
                freq.swap(tmp);
            }

            // IFFT
            FFT2D(freq, true);

            // нормализация
            std::vector<std::vector<double>> img(h, std::vector<double>(w));
            double mn = 1e9, mx = -1e9;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    img[y][x] = std::real(freq[y][x]);
                    mn = std::min(mn, img[y][x]);
                    mx = std::max(mx, img[y][x]);
                }
            if (mx - mn < 1e-12) mx = mn + 1.0;

            Bitmap^ bmp = gcnew Bitmap(w, h);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    int c = (int)((img[y][x] - mn) / (mx - mn) * 255);
                    if (c < 0) c = 0; if (c > 255) c = 255;
                    bmp->SetPixel(x, y, Color::FromArgb(c, c, c));
                }
            return bmp;
        }

        void DrawAll() {
            int w = 256;
            int h = 256;

            // исходные купола
            std::vector<std::vector<double>> field(h, std::vector<double>(w, 0.0));
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    double xx = (x - w / 3.0);
                    double yy = (y - h / 3.0);
                    field[y][x] = exp(-(xx * xx + yy * yy) / 1600.0);
                    xx = (x - 2 * w / 3.0);
                    yy = (y - h / 2.0);
                    field[y][x] += 0.8 * exp(-(xx * xx + yy * yy) / 6400.0);
                }

            // зашумленные купола
            std::vector<std::vector<double>> noisy = field;
            std::mt19937 rng((unsigned)time(nullptr));
            std::normal_distribution<double> gaussNoise(0, 0.05);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    if (field[y][x] > 0.01)
                        noisy[y][x] += gaussNoise(rng);

            // отрисовка исходных и зашумленных
            Bitmap^ bmpOriginal = gcnew Bitmap(w, h);
            Bitmap^ bmpNoisy = gcnew Bitmap(w, h);
            NormalizeImage(field, bmpOriginal);
            NormalizeImage(noisy, bmpNoisy);
            pictureBoxOriginal->Image = bmpOriginal;
            pictureBoxNoisy->Image = bmpNoisy;

            // спектр зашумленного
            std::vector<std::vector<std::complex<double>>> freq(h, std::vector<std::complex<double>>(w));
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    freq[y][x] = noisy[y][x];
            FFT2D(freq, false);

            Bitmap^ bmpSpec = gcnew Bitmap(w, h);
            DrawSpectrum(freq, bmpSpec);
            pictureBoxSpectrum->Image = bmpSpec;

            // фильтрованный результат
            Bitmap^ bmpFiltered = ApplyLowPassAndIFFT(freq, 30.0); // радиус low-pass
            pictureBoxFiltered->Image = bmpFiltered;
        }
    };
}
