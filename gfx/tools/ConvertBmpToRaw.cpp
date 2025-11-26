// предполагается, что Bitmap имеет методы:
// int Width() const; int Height() const;
// Bitmap::Depth GetDepth() const;
// const uint8_t* Data() const; size_t RowStride() const;

void ConvertBMPToRaw(const fs::path& path, const fs::path& outPath = "output.raw") {
	HBITMAP hbm = static_cast<HBITMAP>(
		::LoadImageW(nullptr, path.wstring().c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE));
	if (!hbm) {
		return;
	}

	BITMAP bm{};
	if (!::GetObject(hbm, sizeof(BITMAP), &bm)) {
		::DeleteObject(hbm);
		return;
	}

	if (bm.bmBitsPixel != 1) {
		::DeleteObject(hbm);
		return;
	}

	const int width = bm.bmWidth;
	const int height = bm.bmHeight;

	// Подготовим BITMAPINFO с местом для 2 RGBQUAD (2 цвета палитры)
	const size_t bmiSize = sizeof(BITMAPINFOHEADER) + 2 * sizeof(RGBQUAD);
	std::vector<uint8_t> bmiBuf(bmiSize);
	BITMAPINFO* pBmi = reinterpret_cast<BITMAPINFO*>(bmiBuf.data());

	ZeroMemory(pBmi, bmiSize);
	pBmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	pBmi->bmiHeader.biWidth = width;
	pBmi->bmiHeader.biHeight = -height; // top-down
	pBmi->bmiHeader.biPlanes = 1;
	pBmi->bmiHeader.biBitCount = 1;
	pBmi->bmiHeader.biCompression = BI_RGB;
	pBmi->bmiHeader.biClrUsed = 2;
	pBmi->bmiHeader.biClrImportant = 2;

	// Заполним палитру (обычно BMP содержит собственную палитру, но гарантируем здесь)
	// Формат RGBQUAD: {B, G, R, Reserved}
	pBmi->bmiColors[0].rgbBlue = 0;
	pBmi->bmiColors[0].rgbGreen = 0;
	pBmi->bmiColors[0].rgbRed = 0;
	pBmi->bmiColors[0].rgbReserved = 0;

	pBmi->bmiColors[1].rgbBlue = 255;
	pBmi->bmiColors[1].rgbGreen = 255;
	pBmi->bmiColors[1].rgbRed = 255;
	pBmi->bmiColors[1].rgbReserved = 0;

	// Расчёт размера буфера, который вернёт GetDIBits: DIB rows выровнены до 4 байт (DWORD)
	const size_t dibRowSize = ((static_cast<size_t>(width) + 31u) / 32u) * 4u;
	const size_t dibSize = dibRowSize * static_cast<size_t>(height);
	std::vector<uint8_t> dibBuffer(dibSize);

	HDC hdc = ::GetDC(nullptr);
	if (!hdc) {
		::DeleteObject(hbm);
		return;
	}

	// Получаем DIB в top-down порядке (biHeight отрицательная)
	int lines = ::GetDIBits(hdc, hbm, 0, static_cast<UINT>(height),
		dibBuffer.data(), pBmi, DIB_RGB_COLORS);
	::ReleaseDC(nullptr, hdc);

	if (lines == 0) {
		::DeleteObject(hbm);
		return;
	}

	// Количество "полезных" байт на строку без DWORD-паддинга: упаковано 8 пикселей в байт
	const size_t packedRowBytes = (static_cast<size_t>(width) + 7u) / 8u;

	std::ofstream file(outPath, std::ios::binary);
	if (!file.is_open()) {
		::DeleteObject(hbm);
		return;
	}

	// dibBuffer сейчас в top->down порядке (из-за bmiHeader.biHeight < 0).
	// В каждой строке первые packedRowBytes байт это упакованные пиксели (остальное — padding).
	for (int y = 0; y < height; ++y) {
		uint8_t* srcRow = dibBuffer.data() + static_cast<size_t>(y) * dibRowSize;
		file.write(reinterpret_cast<char*>(srcRow), static_cast<std::streamsize>(packedRowBytes));
	}

	file.close();
	::DeleteObject(hbm);
}
