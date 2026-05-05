#include <iostream>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <chrono>
#include <map>
#include <queue>
#include <vector>
using namespace std;

struct HuffmanNode {
    char ch;
    int freq;
    HuffmanNode *left, *right;

    HuffmanNode(char c, int f) {
        ch = c;
        freq = f;
        left = right = NULL;
    }
};

struct Compare {
    bool operator()(HuffmanNode* a, HuffmanNode* b) {
        return a->freq > b->freq;
    }
};

string addExtension(string filename) {
    if (filename.find('.') == string::npos) {
        return filename + ".txt";
    }
    return filename;
}

bool fileExists(string filename) {
    struct stat fileInfo;
    return stat(filename.c_str(), &fileInfo) == 0;
}

bool confirmOverwrite(string filename) {
    if (fileExists(filename)) {
        char confirm;
        cout << filename << " already exists. Overwrite? (y/n): ";
        cin >> confirm;

        if (confirm != 'y' && confirm != 'Y') {
            return false;
        }
    }
    return true;
}

long getFileSize(string filename) {
    struct stat fileInfo;

    if (stat(filename.c_str(), &fileInfo) != 0) {
        return -1;
    }

    return fileInfo.st_size;
}

void showSmallFileWarning(string filename) {
    long size = getFileSize(filename);

    if (size > 0 && size < 200) {
        cout << "\nWarning: This file is very small.\n";
        cout << "Compression may not reduce the file size because of metadata overhead.\n";
    }
}

// ================= RLE =================

bool compressRLE(string inputFile, string outputFile) {
    ifstream in(inputFile, ios::binary);
    ofstream out(outputFile, ios::binary);

    if (!in) {
        cout << "Input file not found!\n";
        return false;
    }

    if (!out) {
        cout << "Cannot create output file!\n";
        return false;
    }

    char current, next;
    int count = 1;

    if (!in.get(current)) {
        cout << "File is empty!\n";
        return false;
    }

    out << "RLE\n";

    while (in.get(next)) {
        if (next == current) {
            count++;
        } else {
            out << count << " " << (int)(unsigned char)current << "\n";
            current = next;
            count = 1;
        }
    }

    out << count << " " << (int)(unsigned char)current << "\n";

    cout << "RLE Compression done!\n";
    return true;
}

bool decompressRLE(string inputFile, string outputFile) {
    ifstream in(inputFile, ios::binary);
    ofstream out(outputFile, ios::binary);

    if (!in) {
        cout << "Compressed file not found!\n";
        return false;
    }

    if (!out) {
        cout << "Cannot create output file!\n";
        return false;
    }

    string header;
    getline(in, header);

    int count, asciiValue;

    while (in >> count >> asciiValue) {
        char ch = (char)asciiValue;

        for (int i = 0; i < count; i++) {
            out << ch;
        }
    }

    cout << "RLE Decompression done!\n";
    return true;
}

// ================= HUFFMAN =================

void generateCodes(HuffmanNode* root, string code, map<char, string>& codes) {
    if (root == NULL) return;

    if (root->left == NULL && root->right == NULL) {
        if (code == "") code = "0";
        codes[root->ch] = code;
        return;
    }

    generateCodes(root->left, code + "0", codes);
    generateCodes(root->right, code + "1", codes);
}

HuffmanNode* buildHuffmanTree(map<char, int>& freq) {
    priority_queue<HuffmanNode*, vector<HuffmanNode*>, Compare> pq;

    for (auto item : freq) {
        pq.push(new HuffmanNode(item.first, item.second));
    }

    while (pq.size() > 1) {
        HuffmanNode* left = pq.top();
        pq.pop();

        HuffmanNode* right = pq.top();
        pq.pop();

        HuffmanNode* parent = new HuffmanNode('\0', left->freq + right->freq);
        parent->left = left;
        parent->right = right;

        pq.push(parent);
    }

    return pq.top();
}

bool compressHuffman(string inputFile, string outputFile) {
    ifstream in(inputFile, ios::binary);

    if (!in) {
        cout << "Input file not found!\n";
        return false;
    }

    string data = "";
    char ch;

    while (in.get(ch)) {
        data += ch;
    }

    in.close();

    if (data.empty()) {
        cout << "File is empty!\n";
        return false;
    }

    map<char, int> freq;

    for (char c : data) {
        freq[c]++;
    }

    HuffmanNode* root = buildHuffmanTree(freq);

    map<char, string> codes;
    generateCodes(root, "", codes);

    string encoded = "";

    for (char c : data) {
        encoded += codes[c];
    }

    ofstream out(outputFile, ios::binary);

    if (!out) {
        cout << "Cannot create output file!\n";
        return false;
    }

    out << "HUFF\n";
    out << data.length() << "\n";
    out << freq.size() << "\n";
    out << encoded.length() << "\n";

    for (auto item : freq) {
        out << (int)(unsigned char)item.first << " " << item.second << "\n";
    }

    out << "DATA\n";

    unsigned char byte = 0;
    int bitCount = 0;

    for (char bit : encoded) {
        byte = byte << 1;

        if (bit == '1') {
            byte = byte | 1;
        }

        bitCount++;

        if (bitCount == 8) {
            out.put(byte);
            byte = 0;
            bitCount = 0;
        }
    }

    if (bitCount > 0) {
        byte = byte << (8 - bitCount);
        out.put(byte);
    }

    out.close();

    cout << "Huffman Compression done!\n";
    return true;
}

bool decompressHuffman(string inputFile, string outputFile) {
    ifstream in(inputFile, ios::binary);

    if (!in) {
        cout << "Compressed file not found!\n";
        return false;
    }

    string header;
    getline(in, header);

    int originalLength;
    int uniqueChars;
    int totalBits;

    in >> originalLength;
    in >> uniqueChars;
    in >> totalBits;

    map<char, int> freq;

    for (int i = 0; i < uniqueChars; i++) {
        int asciiValue, frequency;
        in >> asciiValue >> frequency;
        freq[(char)asciiValue] = frequency;
    }

    string dummy;
    getline(in, dummy);
    getline(in, dummy);

    HuffmanNode* root = buildHuffmanTree(freq);

    ofstream out(outputFile, ios::binary);

    if (!out) {
        cout << "Cannot create output file!\n";
        return false;
    }

    if (root->left == NULL && root->right == NULL) {
        for (int i = 0; i < originalLength; i++) {
            out << root->ch;
        }

        out.close();
        cout << "Huffman Decompression done!\n";
        return true;
    }

    HuffmanNode* current = root;
    char byte;
    int bitsRead = 0;
    int decodedCount = 0;

    while (in.get(byte) && bitsRead < totalBits) {
        unsigned char b = (unsigned char)byte;

        for (int i = 7; i >= 0 && bitsRead < totalBits; i--) {
            int bit = (b >> i) & 1;

            if (bit == 0) {
                current = current->left;
            } else {
                current = current->right;
            }

            if (current->left == NULL && current->right == NULL) {
                out << current->ch;
                decodedCount++;

                if (decodedCount == originalLength) {
                    break;
                }

                current = root;
            }

            bitsRead++;
        }
    }

    out.close();

    cout << "Huffman Decompression done!\n";
    return true;
}

// ================= COMMON FUNCTIONS =================

string detectAlgorithm(string compressedFile) {
    ifstream in(compressedFile, ios::binary);

    if (!in) {
        return "NONE";
    }

    string header;
    getline(in, header);

    if (header == "RLE") return "RLE";
    if (header == "HUFF") return "HUFF";

    return "UNKNOWN";
}

bool autoCompress(string inputFile, string outputFile, string& selectedAlgorithm) {
    string tempRLE = "temp_rle.rle";
    string tempHuff = "temp_huffman.huf";

    bool rleSuccess = compressRLE(inputFile, tempRLE);
    bool huffSuccess = compressHuffman(inputFile, tempHuff);

    if (!rleSuccess || !huffSuccess) {
        remove(tempRLE.c_str());
        remove(tempHuff.c_str());
        return false;
    }

    long rleSize = getFileSize(tempRLE);
    long huffSize = getFileSize(tempHuff);
    long originalSize = getFileSize(inputFile);

    cout << "\n===== Algorithm Comparison =====\n";
    cout << "Original Size: " << originalSize << " bytes\n";
    cout << "RLE Size: " << rleSize << " bytes\n";
    cout << "Huffman Size: " << huffSize << " bytes\n";

    if (rleSize >= originalSize && huffSize >= originalSize) {
        cout << "Compression not efficient. Keeping original file.\n";

        ifstream src(inputFile, ios::binary);
        ofstream dest(outputFile, ios::binary);
        dest << src.rdbuf();

        selectedAlgorithm = "No Compression";

        remove(tempRLE.c_str());
        remove(tempHuff.c_str());

        return true;
    }

    if (rleSize <= huffSize) {
        ifstream src(tempRLE, ios::binary);
        ofstream dest(outputFile, ios::binary);
        dest << src.rdbuf();

        selectedAlgorithm = "Run-Length Encoding (RLE)";
        cout << "Auto Selected Algorithm: RLE\n";
    } else {
        ifstream src(tempHuff, ios::binary);
        ofstream dest(outputFile, ios::binary);
        dest << src.rdbuf();

        selectedAlgorithm = "Huffman Coding";
        cout << "Auto Selected Algorithm: Huffman Coding\n";
    }

    remove(tempRLE.c_str());
    remove(tempHuff.c_str());

    return true;
}

void showCompressionRatio(string originalFile, string compressedFile) {
    long originalSize = getFileSize(originalFile);
    long compressedSize = getFileSize(compressedFile);

    if (originalSize == -1 || compressedSize == -1) {
        cout << "File not found for comparison!\n";
        return;
    }

    if (originalSize == 0) {
        cout << "Original file is empty!\n";
        return;
    }

    double reduction = ((double)(originalSize - compressedSize) / originalSize) * 100;

    cout << "\nOriginal Size: " << originalSize << " bytes\n";
    cout << "Compressed Size: " << compressedSize << " bytes\n";
    cout << "Reduction: " << reduction << "%\n";
}

bool compareFiles(string file1, string file2) {
    ifstream f1(file1, ios::binary);
    ifstream f2(file2, ios::binary);

    if (!f1 || !f2) {
        return false;
    }

    char ch1, ch2;

    while (true) {
        bool read1 = (bool)f1.get(ch1);
        bool read2 = (bool)f2.get(ch2);

        if (read1 != read2) {
            return false;
        }

        if (!read1 && !read2) {
            return true;
        }

        if (ch1 != ch2) {
            return false;
        }
    }
}

void generateReport(string originalFile, string compressedFile, double compressionTime, string algorithm) {
    long originalSize = getFileSize(originalFile);
    long compressedSize = getFileSize(compressedFile);

    if (originalSize <= 0 || compressedSize < 0) {
        cout << "Cannot generate report!\n";
        return;
    }

    double reduction = ((double)(originalSize - compressedSize) / originalSize) * 100;

    string status;

    if (compressedSize < originalSize) {
        status = "Efficient Compression";
    } else if (compressedSize == originalSize) {
        status = "No Compression Applied";
    } else {
        status = "Inefficient Compression";
    }

    ofstream report("report.txt");

    report << "===== File Compression Report =====\n";
    report << "Original File: " << originalFile << "\n";
    report << "Compressed File: " << compressedFile << "\n";
    report << "Original Size: " << originalSize << " bytes\n";
    report << "Compressed Size: " << compressedSize << " bytes\n";
    report << "Reduction: " << reduction << "%\n";
    report << "Algorithm Used: " << algorithm << "\n";
    report << "Compression Status: " << status << "\n";
    report << "Compression Time: " << compressionTime << " seconds\n";
    report << "Status: Compression process completed\n";

    report.close();

    cout << "Report generated: report.txt\n";
}

void saveHistory(string originalFile, string compressedFile, double compressionTime, string algorithm) {
    long originalSize = getFileSize(originalFile);
    long compressedSize = getFileSize(compressedFile);

    if (originalSize <= 0 || compressedSize < 0) {
        return;
    }

    double reduction = ((double)(originalSize - compressedSize) / originalSize) * 100;

    ofstream history("history.txt", ios::app);

    history << "File: " << originalFile
            << " | Compressed: " << compressedFile
            << " | Original Size: " << originalSize << " bytes"
            << " | Compressed Size: " << compressedSize << " bytes"
            << " | Reduction: " << reduction << "%"
            << " | Algorithm: " << algorithm
            << " | Time: " << compressionTime << " sec\n";

    history.close();

    cout << "History saved: history.txt\n";
}

void viewHistory() {
    ifstream history("history.txt");

    if (!history) {
        cout << "No history found!\n";
        return;
    }

    string line;

    cout << "\n===== Compression History =====\n";

    while (getline(history, line)) {
        cout << line << endl;
    }

    history.close();
}

void clearHistory() {
    ofstream history("history.txt");

    if (!history) {
        cout << "Could not clear history!\n";
        return;
    }

    history.close();
    cout << "History cleared successfully!\n";
}

// ================= MAIN =================

int main() {
    int choice;

    do {
        cout << "\n==== File Compression Tool ====\n";
        cout << "1. Compress File\n";
        cout << "2. Decompress File\n";
        cout << "3. Compare Files\n";
        cout << "4. View History\n";
        cout << "5. Clear History\n";
        cout << "6. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch(choice) {
            case 1: {
                string inputFile, outputFile;
                int algorithm;
                string algorithmName;

                cout << "Enter input file name: ";
                cin >> inputFile;
                inputFile = addExtension(inputFile);
                showSmallFileWarning(inputFile);

                cout << "\nChoose Compression Algorithm:\n";
                cout << "1. Run-Length Encoding (RLE)\n";
                cout << "2. Huffman Coding\n";
                cout << "3. Auto Select Best Algorithm\n";
                cout << "Enter choice: ";
                cin >> algorithm;

                cout << "Enter compressed file name: ";
                cin >> outputFile;

                if (outputFile.find('.') == string::npos) {
                    if (algorithm == 1) {
                        outputFile += ".rle";
                    } else if (algorithm == 2) {
                        outputFile += ".huf";
                    } else if (algorithm == 3) {
                        outputFile += ".cmp";
                    }
                }

                if (!confirmOverwrite(outputFile)) {
                    cout << "Compression cancelled.\n";
                    break;
                }

                auto start = chrono::high_resolution_clock::now();

                bool success = false;

                if (algorithm == 1) {
                    success = compressRLE(inputFile, outputFile);
                    algorithmName = "Run-Length Encoding (RLE)";
                } else if (algorithm == 2) {
                    success = compressHuffman(inputFile, outputFile);
                    algorithmName = "Huffman Coding";
                } else if (algorithm == 3) {
                    success = autoCompress(inputFile, outputFile, algorithmName);
                } else {
                    cout << "Invalid algorithm choice!\n";
                    break;
                }

                auto end = chrono::high_resolution_clock::now();
                chrono::duration<double> duration = end - start;

                if (!success) {
                    cout << "Compression failed!\n";
                    break;
                }

                showCompressionRatio(inputFile, outputFile);
                cout << "Compression Time: " << duration.count() << " seconds\n";

                generateReport(inputFile, outputFile, duration.count(), algorithmName);
                saveHistory(inputFile, outputFile, duration.count(), algorithmName);

                break;
            }

            case 2: {
                string inputFile, outputFile, originalFile;

                cout << "Enter compressed file name: ";
                cin >> inputFile;

                if (inputFile.find('.') == string::npos) {
                    inputFile += ".cmp";
                }

                cout << "Enter output decompressed file name: ";
                cin >> outputFile;
                outputFile = addExtension(outputFile);

                if (!confirmOverwrite(outputFile)) {
                    cout << "Decompression cancelled.\n";
                    break;
                }

                string algorithm = detectAlgorithm(inputFile);

                auto start = chrono::high_resolution_clock::now();

                bool success = false;

                if (algorithm == "RLE") {
                    cout << "Detected Algorithm: Run-Length Encoding (RLE)\n";
                    cout << "Starting decompression...\n";
                    success = decompressRLE(inputFile, outputFile);

                } else if (algorithm == "HUFF") {
                    cout << "Detected Algorithm: Huffman Coding\n";
                    cout << "Starting decompression...\n";
                    success = decompressHuffman(inputFile, outputFile);

                } else {
                    cout << "File was not compressed. Copying original content...\n";

                    ifstream src(inputFile, ios::binary);
                    ofstream dest(outputFile, ios::binary);
                    dest << src.rdbuf();

                    cout << "File copied successfully.\n";
                    success = true;
                }

                auto end = chrono::high_resolution_clock::now();
                chrono::duration<double> duration = end - start;

                if (!success) {
                    cout << "Decompression failed!\n";
                    break;
                }

                cout << "Decompression Time: " << duration.count() << " seconds\n";

                cout << "Enter original file name for verification: ";
                cin >> originalFile;
                originalFile = addExtension(originalFile);

                if (compareFiles(originalFile, outputFile)) {
                    cout << "Verification successful: Original file restored!\n";
                } else {
                    cout << "Verification failed: Files are different!\n";
                }

                break;
            }

            case 3: {
                string file1, file2;

                cout << "Enter first file name: ";
                cin >> file1;
                file1 = addExtension(file1);

                cout << "Enter second file name: ";
                cin >> file2;
                file2 = addExtension(file2);

                if (compareFiles(file1, file2)) {
                    cout << "Files are same!\n";
                } else {
                    cout << "Files are different!\n";
                }

                break;
            }

            case 4:
                viewHistory();
                break;

            
            case 5:
                clearHistory();
                break;
            case 6:
                cout << "Exit...\n";
                break;

            default:
                cout << "Invalid choice!\n";
                break;
        }

    } while(choice != 6);

    return 0;
}