// ---- your own pictures on the wall (v1.28) ----
// Any picture in ViceLiving\my-pictures\ gets a frame of the shop whose shape fits it: own-pictures.txt lists them
//   model|the picture's texture in it|left|top|right|bottom of the picture in that texture (0..1)|how wide|how high it hangs (m)
// Which picture went where is kept in my-pictures\places.txt (model|file), so what already hangs on your walls stays what it is.
struct Frame { std::string model; uint64_t key; float u0, v0, u1, v1, w, h; };
std::vector<Frame> g_frames;
std::wstring g_mine, g_previews;  // ...\ViceLiving\my-pictures\ ; ...\ViceLiving\phone\mine\ 
template <class T> struct Com { T* p = nullptr; ~Com() { if (p) p->Release(); } T** operator&() { return &p; } T* operator->() const { return p; } operator T*() const { return p; } };
// The picture the right way up (a phone writes down how it was held instead of turning the picture)
bool openPicture(IWICImagingFactory* f, const std::wstring& path, Com<IWICBitmapSource>& out, UINT* w, UINT* h) {
    Com<IWICBitmapDecoder> d;
    Com<IWICBitmapFrameDecode> fr;
    if (FAILED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(d->GetFrame(0, &fr))) return false;
    UINT how = 1;
    Com<IWICMetadataQueryReader> m;
    if (SUCCEEDED(fr->GetMetadataQueryReader(&m)))
        for (const wchar_t* q : {L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}"}) {
            PROPVARIANT v;
            PropVariantInit(&v);
            if (SUCCEEDED(m->GetMetadataByName(q, &v)) && v.vt == VT_UI2) how = v.uiVal;
            PropVariantClear(&v);
        }
    static const WICBitmapTransformOptions turns[9] = {WICBitmapTransformRotate0, WICBitmapTransformRotate0, WICBitmapTransformFlipHorizontal, WICBitmapTransformRotate180, WICBitmapTransformFlipVertical,
        WICBitmapTransformOptions(WICBitmapTransformRotate270 | WICBitmapTransformFlipHorizontal), WICBitmapTransformRotate90, WICBitmapTransformOptions(WICBitmapTransformRotate90 | WICBitmapTransformFlipHorizontal), WICBitmapTransformRotate270};
    Com<IWICBitmapFlipRotator> r;
    Com<IWICBitmap> whole;
    if (how > 1 && how < 9 && SUCCEEDED(f->CreateBitmapFromSource(fr, WICBitmapCacheOnLoad, &whole)) && SUCCEEDED(f->CreateBitmapFlipRotator(&r)) && SUCCEEDED(r->Initialize(whole, turns[how])))
        out.p = r, r->AddRef();
    else out.p = fr, fr->AddRef();
    return SUCCEEDED(out.p->GetSize(w, h)) && *w > 0 && *h > 0;
}
float shapeOf(IWICImagingFactory* f, const std::wstring& path) {
    Com<IWICBitmapSource> s;
    UINT w = 0, h = 0;
    return openPicture(f, path, s, &w, &h) ? float(w) / float(h) : 0.f;
}
void preview(IWICImagingFactory* f, const Pixels& p, int x0, int y0, int x1, int y1, float shape, const std::wstring& to) {
    Com<IWICBitmap> b;
    Com<IWICBitmapClipper> c;
    Com<IWICBitmapScaler> s;
    Com<IWICFormatConverter> k;
    Com<IWICStream> o;
    Com<IWICBitmapEncoder> e;
    Com<IWICBitmapFrameEncode> fr;
    const WICRect r{x0, y0, x1 - x0, y1 - y0};
    const UINT w = UINT(shape >= 1 ? 440 : 440 * shape), h = UINT(shape >= 1 ? 440 / shape : 440);
    WICPixelFormatGUID bgr = GUID_WICPixelFormat24bppBGR;
    if (FAILED(f->CreateBitmapFromMemory(p.w, p.h, GUID_WICPixelFormat32bppRGBA, p.w * 4, UINT(p.p.size()), const_cast<BYTE*>(p.p.data()), &b)) || FAILED(f->CreateBitmapClipper(&c)) || FAILED(c->Initialize(b, &r)) ||
        FAILED(f->CreateBitmapScaler(&s)) || FAILED(s->Initialize(c, std::max(8u, w), std::max(8u, h), WICBitmapInterpolationModeFant)) || FAILED(f->CreateFormatConverter(&k)) ||
        FAILED(k->Initialize(s, bgr, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(f->CreateStream(&o)) || FAILED(o->InitializeFromFilename(to.c_str(), GENERIC_WRITE)) ||
        FAILED(f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &e)) || FAILED(e->Initialize(o, WICBitmapEncoderNoCache)) || FAILED(e->CreateNewFrame(&fr, nullptr)) || FAILED(fr->Initialize(nullptr)) ||
        FAILED(fr->SetSize(std::max(8u, w), std::max(8u, h))) || FAILED(fr->SetPixelFormat(&bgr)) || FAILED(fr->WriteSource(k, nullptr)) || FAILED(fr->Commit())) return;
    e->Commit();
}
bool loadOwn(const std::wstring& path, const Frame& to, Pixels* out) {
    Com<IWICImagingFactory> f;
    Com<IWICBitmapSource> src;
    UINT w = 0, h = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) || !openPicture(f, path, src, &w, &h)) return false;
    const float has = float(w) / float(h), wants = to.w / to.h, cut = std::min(has, wants) / std::max(has, wants);
    WICRect r{0, 0, INT(w), INT(h)};
    int x0 = int(std::lround(to.u0 * kSide)), y0 = int(std::lround(to.v0 * kSide)), x1 = int(std::lround(to.u1 * kSide)), y1 = int(std::lround(to.v1 * kSide));
    const int fx0 = x0, fy0 = y0, fx1 = x1, fy1 = y1;
    if (cut > 0.7f) {  // nearly its shape: a little is cut off
        if (has > wants) r.Width = std::max(1, INT(h * wants)), r.X = (INT(w) - r.Width) / 2;
        else r.Height = std::max(1, INT(w / wants)), r.Y = (INT(h) - r.Height) / 2;
    } else if (has > wants) { const int d = int((y1 - y0) * (1 - cut) / 2); y0 += d, y1 -= d; }  // quite another shape: all of it, with white around
    else { const int d = int((x1 - x0) * (1 - cut) / 2); x0 += d, x1 -= d; }
    const UINT nw = UINT(std::max(1, x1 - x0)), nh = UINT(std::max(1, y1 - y0));
    Com<IWICBitmapClipper> c;
    Com<IWICBitmapScaler> s;
    Com<IWICFormatConverter> k;
    std::vector<uint8_t> px(size_t(nw) * nh * 4);
    if (FAILED(f->CreateBitmapClipper(&c)) || FAILED(c->Initialize(src, &r)) || FAILED(f->CreateFormatConverter(&k)) || FAILED(k->Initialize(c, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) ||
        FAILED(f->CreateBitmapScaler(&s)) || FAILED(s->Initialize(k, nw, nh, UINT(r.Width) > nw ? WICBitmapInterpolationModeFant : WICBitmapInterpolationModeHighQualityCubic)) || FAILED(s->CopyPixels(nullptr, nw * 4, UINT(px.size()), px.data()))) return false;
    out->w = out->h = kSide;
    out->p.resize(size_t(kSide) * kSide * 4);
    for (int y = 0; y < int(kSide); ++y)
        for (int x = 0; x < int(kSide); ++x) {  // past the frame (a canvas' sides): the picture's edge goes on
            const int cx = std::clamp(x, fx0, fx1 - 1), cy = std::clamp(y, fy0, fy1 - 1);
            uint8_t* o = &out->p[(size_t(y) * kSide + size_t(x)) * 4];
            if (cx < x0 || cx >= x1 || cy < y0 || cy >= y1) { o[0] = o[1] = o[2] = 244, o[3] = 255; continue; }
            const uint8_t* q = &px[(size_t(cy - y0) * nw + size_t(cx - x0)) * 4];
            for (int i = 0; i < 3; ++i) o[i] = uint8_t((q[2 - i] * q[3] + 244 * (255 - q[3]) + 127) / 255);  // see-through: white behind it. (Asked for RGBA, a shrunk JPG still came as BGR)
            o[3] = 255;
        }
    preview(f, *out, fx0, fy0, fx1, fy1, wants, g_previews + wide(to.model) + L".jpg");
    return true;
}
void readOwn(const std::wstring& data) {
    std::ifstream in((data + L"own-pictures.txt").c_str());
    for (std::string l; std::getline(in, l);) {
        Frame f{};
        char m[96] = {};
        unsigned long long key = 0;
        if (l.empty() || l[0] == '#' || sscanf_s(l.c_str(), "%95[^|]|%llx|%f|%f|%f|%f|%f|%f", m, unsigned(sizeof m), &key, &f.u0, &f.v0, &f.u1, &f.v1, &f.w, &f.h) != 8) continue;
        if (!key || !(f.w > 0) || !(f.h > 0) || !(f.u0 >= 0 && f.u0 < f.u1 && f.u1 <= 1 && f.v0 >= 0 && f.v0 < f.v1 && f.v1 <= 1)) continue;
        f.model = m, f.key = key;
        g_frames.push_back(f);
    }
    if (g_frames.empty()) return;
    g_mine = data + L"my-pictures\\", g_previews = data + L"phone\\mine\\";
    CreateDirectoryW(g_mine.c_str(), nullptr), CreateDirectoryW(g_previews.c_str(), nullptr);
    std::vector<std::wstring> files;
    WIN32_FIND_DATAW d{};
    if (const HANDLE h = FindFirstFileW((g_mine + L"*").c_str(), &d); h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring n = d.cFileName;
            const size_t dot = n.rfind(L'.');
            if ((d.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN)) || dot == std::wstring::npos || n.find(L'|') != std::wstring::npos) continue;
            for (const wchar_t* e : {L".png", L".jpg", L".jpeg", L".bmp", L".webp", L".gif", L".tif", L".tiff", L".heic"}) if (!_wcsicmp(n.c_str() + dot, e)) { files.push_back(n); break; }
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
    std::sort(files.begin(), files.end(), [](const std::wstring& a, const std::wstring& b) {
        return CompareStringEx(LOCALE_NAME_INVARIANT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS, a.c_str(), -1, b.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN;
    });
    std::vector<std::wstring> on(g_frames.size());  // the file each frame shows
    std::ifstream was((g_mine + L"places.txt").c_str());
    for (std::string l; std::getline(was, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        const size_t a = l.find('|');
        if (a == std::string::npos || l[0] == '#') continue;
        const std::wstring n = wide(l.substr(a + 1));
        for (size_t i = 0; i < g_frames.size(); ++i)
            if (g_frames[i].model == l.substr(0, a) && on[i].empty() && std::find(files.begin(), files.end(), n) != files.end() && std::find(on.begin(), on.end(), n) == on.end()) on[i] = n;
    }
    was.close();
    Com<IWICImagingFactory> f;
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    size_t left = 0;
    std::vector<std::wstring> bad;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))))
        for (const std::wstring& n : files) {
            if (std::find(on.begin(), on.end(), n) != on.end()) continue;
            const float s = shapeOf(f, g_mine + n);
            if (s <= 0) { log("%s couldn't be read as a picture", utf8(n).c_str()), bad.push_back(n); continue; }
            size_t best = g_frames.size();
            float off = 1e9f;
            for (size_t i = 0; i < g_frames.size(); ++i)
                if (const float o = std::fabs(std::log(s / (g_frames[i].w / g_frames[i].h))); on[i].empty() && o < off - 0.02f) off = o, best = i;  // (alike: the first in the list)
            if (best == g_frames.size()) { ++left; continue; }
            on[best] = n;
        }
    if (f.p) f.p->Release(), f.p = nullptr;
    if (com) CoUninitialize();
    std::ofstream places((g_mine + L"places.txt").c_str(), std::ios::binary);
    places << "# Which of your pictures hangs in which frame. Vice Living writes this when the game starts; delete a line and that picture gets a new frame.\r\n";
    for (size_t i = 0; i < g_frames.size(); ++i) {
        if (on[i].empty()) { DeleteFileW((g_previews + wide(g_frames[i].model) + L".jpg").c_str()); continue; }
        places << g_frames[i].model << "|" << utf8(on[i]) << "\r\n";
        g_pictures.push_back({{"my-pictures/" + utf8(on[i]), vlpic::Art, g_frames[i].key}, g_mine + on[i], {}, 1 + int(g_frames[i].key & 3), int(i)});
    }
    for (const std::wstring& n : bad) places << "?|" << utf8(n) << "\r\n";  // (the phone says so)
    if (left) log("%zu of your pictures found no frame: there are %zu", left, g_frames.size());
}
