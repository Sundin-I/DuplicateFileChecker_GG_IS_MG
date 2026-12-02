#include <algorithm>
#include <cstdint>
#include <string>
#include <fstream>
#include <vector>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <iomanip>

struct File {
public:
    std::string fileName;
    std::string filePath;
    std::uintmax_t fileSize = 0;
    std::string contentHash = ""; // Only calculate when needed
    std::string extension;

    // FNV-1a 64-bit hash of the file's contents.
    // Reads the file in 64 KB chunks so large files don't need to fit in memory.
    // If the file can't be opened or read, contentHash stays empty and the
    // file is left out of duplicate matching.
    void computeHash() {
        if (!contentHash.empty()) {
            return; // exits the function if the hash string has something
        }

        std::ifstream in(filePath, std::ios::binary);
        if (!in) {
            return;//exits in the case of an unsuccessfully opened file
        }
//the constants below are used by the FNV-1a 64 hashing algorithm
        const std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
        const std::uint64_t FNV_PRIME = 1099511628211ULL;
        //ULL = unsigned long long integer liternal
        std::uint64_t hash = FNV_OFFSET_BASIS;//

        std::vector<char> buffer(64 * 1024);//for buffered reading where 64KB is processed at a time
        while (in) {//in a usable state
            in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));//   for returning a pointer to the 1st character in the buffer
            std::streamsize bytesRead = in.gcount();  // based on the most recent read operation, this will returns how many characters were read.
            for (std::streamsize i = 0; i < bytesRead; i++) {// hashinb operation 
                hash ^= static_cast<unsigned char>(buffer[i]); // starting with the XOR
                hash *= FNV_PRIME;     //afterwhich, the result gets multiplied by the FNV prime 
            }
        }

        if (in.bad()) {
            return; // read error partway through, don't trust a partial hash
        }
   //since the hash is an integer, it becomes a hexadecimal so it can be stored as a string
        std::ostringstream out;
        out << std::hex << std::setw(16) << std::setfill('0') << hash;
        contentHash = out.str();// for storing the calculated hash in the File object
    }
};

// Byte-by-byte comparison of two files.
// FNV-1a is fast but not collision-proof, so this is run before any deletion
// to guarantee we never delete a file that only shares a hash by coincidence.
inline bool sameContent(const File& a, const File& b) {   //verification for the case of two files containing identical data
    if (a.fileSize != b.fileSize) {//files can't be identical and are checked byte by byte
        return false;
    }

    std::ifstream inA(a.filePath, std::ios::binary);//opens first file
    std::ifstream inB(b.filePath, std::ios::binary);  // opens 2nd file
    if (!inA || !inB) {
        return false;
    }

    std::vector<char> bufA(64 * 1024);//buffer storing contents of 1st file
    std::vector<char> bufB(64 * 1024);//buffer storing contents in second file
    while (inA && inB) {//in chunks, both files are read 
        inA.read(bufA.data(), static_cast<std::streamsize>(bufA.size()));
        inB.read(bufB.data(), static_cast<std::streamsize>(bufB.size()));
        std::streamsize nA = inA.gcount();
        std::streamsize nB = inB.gcount();
        if (nA != nB) {//for comparing #of bytes
            return false;
        }
        if (!std::equal(bufA.begin(), bufA.begin() + nA, bufB.begin())) {
            return false;//autal byte comparision
        }
    }
    return inA.eof() && inB.eof();
}
