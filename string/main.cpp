#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <windows.h>
using namespace std;

struct TrieNode
{
    vector<TrieNode*> children;
    bool isEnd;
    u8string letter;
    static map<u8string, int> alphabetMap;
    static void setAlphabet(map<u8string, int>& m)
    {
        alphabetMap = m;
    }
    static int alphabetSize()
    {
        return static_cast<int>(alphabetMap.size());
    }
    TrieNode()
    {
        isEnd = false;
        children.assign(alphabetSize(), nullptr);
        letter = u8"#";
    }
    ~TrieNode()
    {
        for (auto child : children)
        {
            delete child;
        }
    }
    void insert(const u8string& word, size_t pos = 0)
    {
        if (pos >= word.size())
        {
            isEnd = true;
            return;
        }
        if (pos + 2 > word.size())
        {
            return;
        }
        u8string ch = word.substr(pos, 2);
        auto it = alphabetMap.find(ch);
        if (it == alphabetMap.end())
        {
            insert(word, pos + 1);
            return;
        }
        int idx = it->second;
        if (children[idx] == nullptr)
        {
            children[idx] = new TrieNode();
            children[idx]->letter = ch;
        }
        children[idx]->insert(word, pos + 2);
    }
    vector<u8string> collectSuffixes()
    {
        vector<u8string> suffixes;
        if (isEnd)
        {
            suffixes.push_back(u8"");
        }
        for (int i = 0; i < alphabetSize(); i++)
        {
            if (children[i] != nullptr)
            {
                vector<u8string> childSuffixes = children[i]->collectSuffixes();
                for (auto& suffix : childSuffixes)
                {
                    suffixes.push_back(children[i]->letter + suffix);
                }
            }
        }
        return suffixes;
    }
    void writeMatches(ofstream& outFile, const u8string& prefix, size_t pos = 0)
    {
        if (pos >= prefix.size())
        {
            vector<u8string> suffixes = collectSuffixes();
            for (const auto& suffix : suffixes)
            {
                outFile.write(reinterpret_cast<const char*>(prefix.data()), static_cast<streamsize>(prefix.size()));
                outFile.write(reinterpret_cast<const char*>(suffix.data()), static_cast<streamsize>(suffix.size()));
                outFile.put('\n');
                cout.write(reinterpret_cast<const char*>(prefix.data()), static_cast<streamsize>(prefix.size()));
                cout.write(reinterpret_cast<const char*>(suffix.data()), static_cast<streamsize>(suffix.size()));
                cout.put('\n');
            }
            cout.flush();
            return;
        }
        if (pos + 2 > prefix.size())
        {
            return;
        }
        u8string ch = prefix.substr(pos, 2);
        auto it = alphabetMap.find(ch);
        if (it == alphabetMap.end())
        {
            return;
        }
        int idx = it->second;
        if (children[idx] == nullptr)
        {
            return;
        }
        children[idx]->writeMatches(outFile, prefix, pos + 2);
    }
};

map<u8string, int> TrieNode::alphabetMap;

struct Trie
{
    TrieNode* root;
    explicit Trie(const vector<u8string>& words)
    {
        root = new TrieNode();
        for (const auto& word : words)
        {
            root->insert(word, 0);
        }
    }
    ~Trie()
    {
        delete root;
    }
    void searchPrefix(ofstream& outFile, const u8string& prefix)
    {
        root->writeMatches(outFile, prefix, 0);
    }
};

static u8string cleanDictLine(const string& line)
{
    u8string result;
    result.reserve(line.size());
    for (char ch : line)
    {
        if (ch != '\r')
        {
            result.push_back(static_cast<char8_t>(ch));
        }
    }
    return result;
}

static u8string consoleInputToU8(const string& line)
{
    string cleaned;
    cleaned.reserve(line.size());
    for (char ch : line)
    {
        if (ch != '\r')
        {
            cleaned.push_back(ch);
        }
    }
    if (cleaned.empty())
    {
        return {};
    }
    UINT codePage = GetConsoleCP();
    if (codePage == 0)
    {
        codePage = CP_ACP;
    }
    int wideLen = MultiByteToWideChar(codePage, 0, cleaned.data(), static_cast<int>(cleaned.size()), nullptr, 0);
    if (wideLen <= 0)
    {
        return {};
    }
    wstring wideStr(wideLen, L'\0');
    MultiByteToWideChar(codePage, 0, cleaned.data(), static_cast<int>(cleaned.size()), wideStr.data(), wideLen);
    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wideStr.data(), wideLen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0)
    {
        return {};
    }
    string utf8Str(utf8Len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wideStr.data(), wideLen, utf8Str.data(), utf8Len, nullptr, nullptr);
    u8string result;
    result.reserve(utf8Str.size());
    for (char ch : utf8Str)
    {
        result.push_back(static_cast<char8_t>(ch));
    }
    return result;
}

int main()
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    map<u8string, int> cyrillicMap;
    u8string alphabet = u8"абвгдѓежзѕијклљмнњопрстќуфхцчџш";
    for (int i = 0; i < 31; i++)
    {
        cyrillicMap[alphabet.substr(2 * i, 2)] = i;
    }
    TrieNode::setAlphabet(cyrillicMap);
    ifstream dictFile("dictionary.txt", ios::binary);
    if (!dictFile.is_open())
    {
        cerr << "Failed to open dictionary.txt\n";
        return 1;
    }
    vector<u8string> words;
    string line;
    while (getline(dictFile, line))
    {
        u8string word = cleanDictLine(line);
        if (!word.empty())
        {
            words.push_back(word);
        }
    }
    dictFile.close();
    Trie trie(words);
    ofstream outFile("results.txt", ios::binary);
    if (!outFile.is_open())
    {
        cerr << "Failed to open results.txt\n";
        return 1;
    }
    while (getline(cin, line))
    {
        u8string prefix = consoleInputToU8(line);
        if (prefix.empty())
        {
            continue;
        }
        trie.searchPrefix(outFile, prefix);
        outFile.flush();
    }
    return 0;
}