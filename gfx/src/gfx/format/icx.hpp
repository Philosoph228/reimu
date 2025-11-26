#pragma once

namespace gfx {
namespace format {

struct IcxEntry {
    size_t offset;
    size_t depth;
    size_t width;
    size_t height;
};

struct IcxHeader {
    size_t nEntries;
};

class IcxDecoder {
public:
    IcxDecoder() = default;
    IcxDecoder(const fs::path& path);
    IcxDecoder(void* data, size_t size);
    IcxDecoder(std::unique_ptr<uint8_t[]> fileBuf, size_t sizeBuf);

    virtual ~IcxDecoder() = default;

private:
    void Decode();

private:
    std::unique_ptr<uint8_t[]> m_fileBuf;
    size_t m_sizeBuf;
};

IcxDecoder::IcxDecoder(const fs::path& path) {
    std::fstream ifile(path, std::ios::in | std::ios::binary);

    if (!ifile) {
        throw std::system_error(errno, std::generic_category(), "Failed to open file: " + path.string());
    }

    ifile.seekg(0, std::ios::end);
    std::streampos sp = ifile.tellg();
    if (sp == std::streampos(-1)) {
        throw std::runtime_error("tellg() failed when determining file size");
    }
    const size_t size = static_cast<size_t>(sp);

    if (size == 0) {
        // Empty file: keep buffer null and size 0
        m_fileBuf = nullptr;
        m_sizeBuf = 0;
        return;
    }

    ifile.seekg(0, std::ios::beg);

    m_fileBuf = std::make_unique<uint8_t[]>(size);
    ifile.read(reinterpret_cast<char*>(m_fileBuf.get()), static_cast<std::streamsize>(size));
    if (!ifile) {
        throw std::runtime_error("Failed to read full file into buffer");
    }
    m_sizeBuf = size;
}

IcxDecoder::IcxDecoder(std::unique_ptr<uint8_t[]> fileBuf, size_t sizeBuf)
    : m_fileBuf(std::move(fileBuf))
    , m_sizeBuf(sizeBuf) {
    if (!m_fileBuf) {
        m_sizeBuf = 0;
    }
}

IcxDecoder::IcxDecoder(void* data, size_t size) {
    if (data == nullptr || size == 0) {
        m_fileBuf = nullptr;
        m_sizeBuf = 0;
        return;
    }

    m_fileBuf = std::make_unique<uint8_t[]>(size);
    std::memcpy(m_fileBuf.get(), data, size);
    m_sizeBuf = size;
}

void IcxDecoder::Decode() {
    if (!m_fileBuf || m_sizeBuf == 0) {
        return;
    }

    static constexpr char MAGIC[4] = {'I', 'C', 'X', '\0x50'};

    uint8_t* readPtr = m_fileBuf.get();

    if (std::memcmp(readPtr, MAGIC, 4)) {
        throw std::runtime_error("Wrong magic");
    }
    readPtr += 4;

    IcxHeader header;
    memcpy(&header, readPtr, sizeof(IcxHeader));
    readPtr += sizeof(IcxHeader);

    for (size_t i = 0; i < header.nEntries; ++i) {
        IcxEntry entry;
        memcpy(&entry, readPtr, sizeof(IcxEntry));
        readPtr += sizeof(IcxEntry);
    }
}

} // namespace format
} // namespace gfx

#include "./icx.inl"
