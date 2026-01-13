#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <zlib.h>
#include <openssl/sha.h>
#include <vector>
#include <unordered_map>
#include <sstream>

using namespace std;
namespace fs = std::filesystem;

string HOME,home;

string compute_SHA(string content) {
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char*>(content.c_str()), content.size(), hash);

    stringstream ss;
    for (int i = 0; i < SHA_DIGEST_LENGTH; ++i) {
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    }
    return ss.str();
}

string hashObject(string fileName,bool flag) {
    ifstream file(fileName);
    string strErr;
    if (!file.is_open()) {
        strErr = "Failed to open file: "+ fileName + "\n";
        return strErr;
    }

    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    string sha1Hash = compute_SHA(content);
    string dirName = ".mygit/objects/" + sha1Hash.substr(0, 2);
    string blobSHA = sha1Hash.substr(2);
    if(fs::exists(dirName + "/" + blobSHA)) {
        return sha1Hash;
    }

    if (flag) {
        content = "blob " + to_string(content.size()) + '\0' + content;
        uLongf compressedSize = compressBound(content.size());
        vector<char> compressedContent(compressedSize);
        if (compress(reinterpret_cast<Bytef*>(compressedContent.data()), &compressedSize, reinterpret_cast<const Bytef*>(content.data()), content.size()) != Z_OK) {
            strErr =  "Failed to compress content\n";
            return strErr;
        }
        compressedContent.resize(compressedSize);

        fs::create_directories(dirName);
        ofstream outFile(dirName + "/" + blobSHA, ios::binary);
        if (!outFile.is_open()) {
            strErr = "Failed to write blob object\n";
            return strErr;
        }
        outFile.write(compressedContent.data(), compressedContent.size());
        outFile.close();
    }
    return sha1Hash;
}

void catFile(string flag,string hash) {
    string dirName, blobSHA, path;
    dirName = ".mygit/objects/" + hash.substr(0,2);
    blobSHA = hash.substr(2);
    path = dirName + "/" + blobSHA;

    auto file = ifstream(path);
    if (!file.is_open()) {
        cout << "Failed to open " << path << " file.\n";
        return;
    }

    const auto content = string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
    auto buf = std::string();
    buf.resize(content.size());
    while (true) {
        auto len = buf.size();
        if (auto res = uncompress((uint8_t*)buf.data(), &len, (const uint8_t*)content.data(), content.size()); res == Z_BUF_ERROR) {
            buf.resize(buf.size() * 2);
        } else if (res != Z_OK) {
        cout << "Failed to uncompress\n ";
            return;
        } else {
            buf.resize(len);
            break;
        }
    }

    if(flag == "-t") {
        cout << string_view(buf).substr(0, buf.find(' ')) << "\n";
    } else if(flag == "-p") {
        cout << string_view(buf).substr(buf.find('\0') + 1);   
  
    } else if(flag == "-s") {
        auto size_pos = buf.find(' ') + 1;
        auto size_end = buf.find('\0', size_pos);
        auto size_str = buf.substr(size_pos, size_end - size_pos);
        auto size = stoi(size_str);
        cout << "file size: " << size << " bytes" << "\n";
    } else {
        cout << "Invalid flag" << endl;
        return;
    }
}

string writeTree(const string& currDir) {
    vector<pair<string,string>> dirEntry;
    string mode,sha,fileName,entry;

    for(const auto &itr : fs::directory_iterator(currDir)){
        fileName = itr.path().filename().string();

        if(fileName == "." || fileName == ".mygit" || fileName == ".." || fileName == ".vscode" || fileName == "mygit" || fileName == "main.cpp" || fileName == ".DS_Store" || fileName == "makefile" || fileName == "README.md")
            continue;

        if(itr.is_directory()){
            mode = "40000";
            sha = writeTree(itr.path().string());
        } else if(itr.is_regular_file()){
            mode = "100644";
            sha = hashObject(itr.path().string(),true);
        } else {
            cout << "Invalid file type\n";
            return "";
        }
        if(!sha.empty()){
            entry = mode + " " + fileName + '\0' + sha;
            dirEntry.push_back({fileName,entry});
        }

    }

    sort(dirEntry.begin(),dirEntry.end());
    string treeContent;
    for(const auto &entry : dirEntry){
        treeContent += entry.second;
    }
    treeContent = "tree " + to_string(treeContent.size()) + '\0' + treeContent;
    string sha1Hash = compute_SHA(treeContent);
    string dirName = ".mygit/objects/" + sha1Hash.substr(0, 2);

    if(fs::exists(dirName + "/" + sha1Hash.substr(2))) {
        return sha1Hash;
    }

    fs::create_directories(dirName);
    string treePath = dirName + "/" + sha1Hash.substr(2);
    
    uLongf compressedSize = compressBound(treeContent.size());
    vector<char> compressedContent(compressedSize);
    if (compress(reinterpret_cast<Bytef*>(compressedContent.data()), &compressedSize, reinterpret_cast<const Bytef*>(treeContent.data()), treeContent.size()) != Z_OK) {
        cout << "Failed to compress content" << endl;
        return "";
    }
    compressedContent.resize(compressedSize);
    ofstream outFile(treePath, ios::binary);
    if (!outFile.is_open()) {
        cout << "Failed to write tree object" << endl;
        return "";
    }
    outFile.write(compressedContent.data(), compressedContent.size());
    outFile.close();
    return sha1Hash;

}

void lsTree(string flag,string hash) {
    string dirName, treeSHA, path;
    dirName = ".mygit/objects/" + hash.substr(0,2);
    treeSHA = hash.substr(2);
    path = dirName + "/" + treeSHA;

    auto file = ifstream(path);
    if (!file.is_open()) {
        cout << "Failed to open " << path << " file.\n";
        return;
    }

    const auto content = string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
    auto buf = std::string();
    buf.resize(content.size());
    while (true) {
        auto len = buf.size();
        if (auto res = uncompress((uint8_t*)buf.data(), &len, (const uint8_t*)content.data(), content.size()); res == Z_BUF_ERROR) {
            buf.resize(buf.size() * 2);
         } else if (res != Z_OK) {
            cout << "Failed to uncompress\n ";
            return;
        } else {
            buf.resize(len);
            break;
        }
    }

    buf = buf.substr(buf.find('\0') + 1);
    if(flag == "--name-only") {
        size_t pos = 0;
        while (pos < buf.size()) {
            size_t mode_end = buf.find(' ', pos);
            string mode = buf.substr(pos, mode_end - pos);
            pos = mode_end + 1;

            size_t name_end = buf.find('\0', pos);
            string name = buf.substr(pos, name_end - pos);
            pos = name_end + 1;
            pos += 40;
            cout << name << "\n";
        }
    } else if(flag == "") {
        size_t pos = 0;
        while (pos < buf.size()) {
            size_t mode_end = buf.find(' ', pos);
            string mode = buf.substr(pos, mode_end - pos);
            pos = mode_end + 1;

            size_t name_end = buf.find('\0', pos);
            string name = buf.substr(pos, name_end - pos);
            pos = name_end + 1;

            string sha = buf.substr(pos, 40);
            pos += 40;

            string type = (mode == "40000") ? "tree" : "blob";
            cout<<flush;
            cout << mode << " " << type << " " << sha << " " << name << "\n";
        }
    } else {
        cout << "Invalid flag" << endl;
        return;
    }
}

void writeToIndex(string fileName,string sha1Hash) {
    string dirName = ".mygit/index";
    ifstream inputfile(dirName);
    if (!inputfile.is_open()) {
        cout << "Failed to write to index\n";
        return;
    }
    
    string line;
    while (getline(inputfile, line)) {
        if (line.find(sha1Hash) != string::npos && line.find(fileName) != string::npos) {
            inputfile.close();
            cout << fileName<<": File already exists in staging area.\n";
            return;
        }else if(line.find(fileName) != string::npos){
            string tempFileName = ".mygit/index.temp";
            ofstream tempFile(tempFileName);
            if (!tempFile.is_open()) {
                cout << "Failed to write to temporary index file\n";
                return;
            }

            ifstream inputFile(dirName);
            if (!inputFile.is_open()) {
                cout << "Failed to read from index file\n";
                return;
            }

            string ln;
            while (getline(inputFile, ln)) {
                if (ln.find(fileName) != string::npos) {
                    tempFile << fileName << " " << sha1Hash << "\n";
                } else {
                    tempFile << ln << "\n";
                }
            }

            inputFile.close();
            tempFile.close();

            fs::rename(tempFileName, dirName);
            inputfile.close();
            return;
        }
    }
    inputfile.close();
    ofstream outfile(dirName, ios::app);
    outfile << fileName << " " << sha1Hash << "\n";
    cout<<fileName<<" "<<sha1Hash<<"\n";
    outfile.close();
}

void itrDir(const string currDir,const string& homeDir) {
    string name;
    for(const auto &itr : fs::directory_iterator(currDir)){
        string fileName = itr.path().filename().string();

        if(fileName == "." || fileName == ".mygit" || fileName == ".." || fileName == ".vscode" || fileName == "mygit" || fileName == "main.cpp" || fileName == ".DS_Store" || fileName == "makefile" || fileName == "README.md")
            continue;
        if(itr.is_directory()){
            itrDir(itr.path().string(),homeDir+"/"+fileName);
        } else if(itr.is_regular_file()){
            string sha = hashObject(itr.path().string(),true);
            if(sha.empty()){
                cout << "Failed to hash object\n";
                return;
            }
            name = homeDir + "/" + fileName;
            writeToIndex(name,sha);
        } else {
            cout << "Invalid file type\n";
            return;
        }
    }
}

void addToStaggingArea(const string& currDir,string fileNames[],int all) {
    string sha1Hash,homedir = fs::current_path();
    homedir = homedir.substr(homedir.find_last_of("/")+1);
    if(all == 0){
        // sha1Hash = writeTree(currDir);
        // if(sha1Hash.empty()){
        // cout << "Failed to write tree\n";
        // return;
        // }
    
        itrDir(currDir,homedir);
    }
    else{
        for(int i=0;i<all;i++){
            if(fs::is_directory(fileNames[i])){
                itrDir(fileNames[i],homedir+"/"+fileNames[i]);
            } else if(fs::is_regular_file(fileNames[i])){

                string sha = hashObject(fileNames[i],true);
                if(sha.empty()){
                    cout << "Failed to hash object\n";
                    return;
                }
                string fileName = homedir + "/" + fileNames[i];
                writeToIndex(fileName,sha);
            } else {
                cout << fileNames[i]<<" :Invalid file type\n";
            }
        }
    }
    cout << "Added to staging area\n";
}

string treeObject(unordered_map<string,string> files,string mainDir) {
    string mode,sha,fileName,entry,name,dir;
    vector<pair<string,string>> dirEntry;
    if(files.empty()){
        cout << "No files to commit\n";
        return "";
    }
    for(auto &itr : fs::directory_iterator(mainDir)){
        fileName = itr.path().string();
        fileName = fileName.substr(fileName.find(home));
        
        if(itr.is_directory()){
            if(itr.path().filename().string() == ".mygit" || itr.path().filename().string() == ".vscode" || itr.path().filename().string() == ".DS_Store")
                continue;

            mode = "40000";
            sha = treeObject(files,itr.path().string());
        } else if(itr.is_regular_file()){
            if(files.find(fileName) == files.end())
                continue;
            mode = "100644";
            sha = files[fileName];
        } else {
            cout << "Invalid file type\n";
            return "";
        }
        if(!sha.empty()){
            entry = mode + " " + fileName + '\0' + sha;
            dirEntry.push_back({fileName,entry});
        }
    }
    if(dirEntry.empty()){
        return "";
    }

    sort(dirEntry.begin(),dirEntry.end());
    string treeContent;
    for(auto &entry : dirEntry){
        treeContent += entry.second;
    }
    treeContent = "tree " + to_string(treeContent.size()) + '\0' + treeContent;
    string sha1Hash = compute_SHA(treeContent);
    string dirName = ".mygit/objects/" + sha1Hash.substr(0, 2);

    if(!fs::exists(dirName + "/" + sha1Hash.substr(2))) {
        fs::create_directories(dirName);
        string treePath = dirName + "/" + sha1Hash.substr(2);
        uLongf compressedSize = compressBound(treeContent.size());
        vector<char> compressedContent(compressedSize);
        if (compress(reinterpret_cast<Bytef*>(compressedContent.data()), &compressedSize, reinterpret_cast<const Bytef*>(treeContent.data()), treeContent.size()) != Z_OK) {
            cout << "Failed to compress content" << endl;
            return "";
        }
        compressedContent.resize(compressedSize);
        ofstream outFile(treePath, ios::binary);
        if (!outFile.is_open()) {
            cout << "Failed to write tree object" << endl;
            return "";
        }
        outFile.write(compressedContent.data(), compressedContent.size());
        outFile.close();   
    }
    return sha1Hash;
}

void appendToTop(const string& filePath, const string& newContent) {

    ifstream inFile(filePath, ios::in | ios::binary);
    stringstream buffer;
    buffer << inFile.rdbuf();
    string existingContent = buffer.str();
    inFile.close();

    string combinedContent = newContent + existingContent;

    ofstream outFile(filePath, ios::out | ios::binary | ios::trunc);
    if (!outFile.is_open()) {
        cout << "Failed to write to file\n";
        return;
    }
    outFile.write(combinedContent.data(), combinedContent.size());
    outFile.close();
}

string commit(string msg){
 
    ifstream headPath(".mygit/HEAD");
    ifstream file(".mygit/index");
    if (!file.is_open()) {
        return ("Failed to open index file\n");
    }
    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();
    if(content.empty()){
        cout << "No files to commit\n";
        return "";
    }
    int pos = 0;
    int name_end;
    string name,sha;
    unordered_map<string, string> files;

    while(pos < content.size()){
        name_end = content.find(' ', pos);
        name = content.substr(pos, name_end - pos);
        pos = name_end + 1;
        sha = content.substr(pos, 40);
        pos += 41;
        files[name] = sha;
    }
    // for(auto itr : files){
    //     cout << itr.first << " " << itr.second << endl;
    // }
    string mainDir = HOME;

    string sha1Hash = treeObject(files,mainDir);
    if(sha1Hash.empty()){
        cout << "Failed to write tree\n";
        return "";
    }
    if(sha1Hash == "exists"){
        return sha1Hash;
    }

    string commitContent = "treeHash:"+ sha1Hash;
    string headFile;
    if(headPath.is_open()){
        string headContent((istreambuf_iterator<char>(headPath)), istreambuf_iterator<char>());
        headPath.close();
        headFile = headContent.substr(headContent.find(':')+1);
        headFile.erase(remove(headFile.begin(), headFile.end(), ' '), headFile.end());
        headFile.erase(remove(headFile.begin(), headFile.end(), '\n'), headFile.end());
        headFile = ".mygit/" + headFile;
    }
    if(fs::exists(headFile)){
        ifstream parentFile(headFile);
        if(parentFile.is_open()){
            string parentContent((istreambuf_iterator<char>(parentFile)), istreambuf_iterator<char>());
            parentFile.close();
            commitContent += " parentHash:"+parentContent;
        }
    } else {
        commitContent += " parentHash:None";
        fs::create_directories(".mygit/refs/heads");
    }
    commitContent += " author:mygit";  
    auto t = std::time(nullptr);
    auto tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    commitContent += " timestamp:" + oss.str() + " ";
    commitContent += "commit message:"+msg;
    string commitHash = compute_SHA(commitContent);

    string dirName = ".mygit/objects/" + commitHash.substr(0, 2);
    fs::create_directories(dirName);
    
    string treePath = dirName + "/" + commitHash.substr(2);

    uLongf compressedSize = compressBound(commitContent.size());
    vector<char> compressedContent(compressedSize);
    if (compress(reinterpret_cast<Bytef*>(compressedContent.data()), &compressedSize, reinterpret_cast<const Bytef*>(commitContent.data()), commitContent.size()) != Z_OK) {
        cout << "Failed to compress content\n";
        return "";
    }
    compressedContent.resize(compressedSize);

    ofstream objFile(treePath, ios::binary);
    if (!objFile.is_open()) {
        cout << "Failed to write commit object\n";
        return "";
    }
    objFile.write(compressedContent.data(), compressedContent.size());
    objFile.close();
    
    ofstream headHash(headFile);
    if (!headHash.is_open()) {
        cout << "Failed to write to HEAD file\n";
        return "";
    }
    headHash << commitHash;
    headHash.close();
    appendToTop(".mygit/logs","commitHash:"+commitHash + "\n" + commitContent + "\n");
    return commitHash;
}

void readLogs() {
    ifstream file(".mygit/logs");
    if (!file.is_open()) {
        cout << "Failed to open logs file\n";
        return;
    }
    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();
    cout << content;
}

void removeDir(const string& dir) {
    for(const auto &itr : fs::directory_iterator(dir)){
        if(itr.is_directory()){
            if(itr.path().filename().string() == ".mygit" || itr.path().filename().string() == ".vscode" || itr.path().filename().string() == ".DS_Store")
                continue;
            removeDir(itr.path().string());
        } else if(itr.is_regular_file()){
            if(itr.path().filename().string() == "main.cpp" || itr.path().filename().string() == "makefile" || itr.path().filename().string() == "mygit" || itr.path().filename().string() == "README.md")
                continue;
            fs::remove(itr.path());
        }
    }
    if(fs::is_empty(dir)){
        fs::remove(dir);
    }
}

void restoreCommit(string treeHash, string dir){
    string dirName = ".mygit/objects/" + treeHash.substr(0, 2);
    string treePath = dirName + "/" + treeHash.substr(2);

    auto file = ifstream(treePath);
    if (!file.is_open()) {
        cout << "Failed to open " << treePath << " file.\n";
        return;
    }

    const auto treeContent = string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
    auto treeBuf = std::string();
    treeBuf.resize(treeContent.size());
    while (true) {
        auto len = treeBuf.size();
        if (auto res = uncompress((uint8_t*)treeBuf.data(), &len, (const uint8_t*)treeContent.data(), treeContent.size()); res == Z_BUF_ERROR) {
            treeBuf.resize(treeBuf.size() * 2);
        } else if (res != Z_OK) {
            cout << "Failed to uncompress\n ";
            return;
        } else {
            treeBuf.resize(len);
            break;
        }
    }
    treeBuf = treeBuf.substr(treeBuf.find('\0') + 1);
    size_t pos = 0;
    removeDir(dir);
    dir = dir.substr(0, dir.find(home));
    while (pos < treeBuf.size()) {
            
            size_t mode_end = treeBuf.find(' ', pos);
            string mode = treeBuf.substr(pos, mode_end - pos);
            pos = mode_end + 1;
    
            size_t name_end = treeBuf.find('\0', pos);
            string name = treeBuf.substr(pos, name_end - pos);
            pos = name_end + 1;
    
            string sha = treeBuf.substr(pos, 40);
            pos += 40;
            string type = (mode == "40000") ? "tree" : "blob";
    
            fs::path path = fs::path(dir) / name;
    
            if (type == "tree") {
                try {
                    fs::path path = fs::path(dir) / name;
                    std::cout << "Creating directory: " << path << std::endl;

                    fs::create_directories(path);
                    restoreCommit(sha, path.string() + "/");
                } catch (const fs::filesystem_error& e) {
                    std::cerr << "Error creating directory '" << path << "': " << e.what() << std::endl;
                }
            } else {
                string dirName = ".mygit/objects/" + sha.substr(0, 2);
                string blobPath = dirName + "/" + sha.substr(2);
                file = ifstream(blobPath);
                if (!file.is_open()) {
                    cout << "Failed to open " << blobPath << " file.\n";
                    return;
                }
    
                const auto content = string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
            auto buf = std::string();
            buf.resize(content.size());
            while (true) {
                auto len = buf.size();
                if (auto res = uncompress((uint8_t*)buf.data(), &len, (const uint8_t*)content.data(), content.size()); res == Z_BUF_ERROR) {
                    buf.resize(buf.size() * 2);
                } else if (res != Z_OK) {
                    cout << "Failed to uncompress\n ";
                    return;
                } else {
                    buf.resize(len);
                    break;
                }
            }
            buf = buf.substr(buf.find('\0') + 1);
            ofstream outFile(path, ios::binary);
            if (!outFile.is_open()) {
                cout << "Failed to write to file\n";
                return;
            }
            outFile.write(buf.data(), buf.size());
            outFile.close();
        }
    }
}

void checkout(string commitHash){
    string dir = ".mygit/objects/" + commitHash.substr(0, 2);
    string commitPath = dir + "/" + commitHash.substr(2);
    auto file = ifstream(commitPath);
    if (!file.is_open()) {
        cout << "Failed to open " << commitPath << " file.\n";
        return;
    }

    const auto content = string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
    auto buf = std::string();
    buf.resize(content.size());
    while (true) {
        auto len = buf.size();
        if (auto res = uncompress((uint8_t*)buf.data(), &len, (const uint8_t*)content.data(), content.size()); res == Z_BUF_ERROR) {
            buf.resize(buf.size() * 2);
        } else if (res != Z_OK) {
            cout << "Failed to uncompress\n ";
            return;
        } else {
            buf.resize(len);
            break;
        }
    }

    int pos = buf.find("treeHash:");
    string treeHash = buf.substr(pos+9, 40);
    pos= buf.find("parentHash:");
    string parentHash = buf.substr(pos+11, 40);

    ifstream headfile(".mygit/HEAD");
    if(headfile.is_open()){
        string headContent((istreambuf_iterator<char>(headfile)), istreambuf_iterator<char>());
        headfile.close();
        string headFile = headContent.substr(headContent.find(':')+1);
        headFile.erase(remove(headFile.begin(), headFile.end(), ' '), headFile.end());
        headFile.erase(remove(headFile.begin(), headFile.end(), '\n'), headFile.end());
        headFile = ".mygit/" + headFile;
        ofstream headHash(headFile);
        if (!headHash.is_open()) {
            cout << "Failed to write to HEAD file\n";
            return;
        }
        headHash << parentHash;
        headHash.close();
    }

    string mainDir = HOME;
    restoreCommit(treeHash, mainDir);
}

void checkCmd(string cmd,char *argv[],int argc) {
    if(cmd == "init") {
        if(argc > 2) {
            cout<<("Too many arguments for 'init' command\n");
            return;
        }
        if(fs::exists(".mygit")) {
            cout<<"Already existing mygit repository in .mygit\n";
            return;
        }
        try{
            fs::create_directory(".mygit");
            fs::create_directory(".mygit/objects");
            fs::create_directory(".mygit/refs");
            ofstream headFile(".mygit/HEAD");
            ofstream logFile(".mygit/logs");
            if(!logFile) {
                perror("Error creating log file\n");
                return;
            }
            logFile.close();
            ofstream indexFile(".mygit/index");
            if (!indexFile) {
                perror("Error creating index file\n");
                return;
            }
            indexFile.close();
            if(!headFile) {
                perror("Error creating HEAD file\n");
                return;
            }
            if(headFile.is_open()) {
                headFile << "refs: refs/heads/master";
                headFile.close();
            }else {
                perror("Error opening HEAD file\n");
                return;
            }
            cout<<"Initialized empty mygit repository in .mygit\n";
        } catch (const fs::filesystem_error& e) {
            cout << e.what() << endl;
        }
        
    } else if(cmd == "cat-file") {
        if(argc < 4) {
            cout<<("Too few arguments for 'cat-file' command\n");
            return;
        }
        if(argc > 4) {
            cout<<("Too many arguments for 'cat-file' command\n");
            return;
        }
        
        catFile(argv[2],argv[3]);

    } else if(cmd == "hash-object") {
       if(argc < 3) {
            cout<<("Too few arguments for 'hash-object' command\n");
            return;
        }
        if(argc > 4) {
            cout<<("Too many arguments for 'hash-object' command\n");
            return;
        }
        string fileName,flag;
        if(argc == 4) {
            flag = argv[2];
            fileName = argv[3];
            if(flag != "-w") {
                cout << "Invalid flag" << endl;
                return;
            }
            cout <<"hash of file: "<< hashObject(fileName,true);
        } else {
            fileName = argv[2];
            cout <<"hash of file:  "<<hashObject(fileName,false);
        }
    } else if(cmd == "write-tree") {
        if(argc > 2) {
            cout<<("Too many arguments for 'write-tree' command\n");
            return;
        }
        string currDir = fs::current_path();
        cout <<"Hash of tree object: "<<writeTree(currDir);
    } else if(cmd == "ls-tree") {
        if(argc < 3) {
            cout<<("Tree hash object missing for 'ls-tree' command\n");
            return;
        }
        if(argc > 4) {
            cout<<("Too many arguments for 'ls-tree' command\n");
            return;
        }
        string treeHash,flag;
        if(argc == 3) {
            flag = "";
            treeHash = argv[2];
            lsTree(flag,treeHash);
        } else {
            flag = argv[2];
            treeHash = argv[3];
            if(flag != "--name-only"){
                cout << "Invalid flag" << endl;
                return;
            }
            lsTree(flag,treeHash);
        }
    } else if(cmd == "add") {
        if(argc < 3) {
            cout<<("Too few arguments for 'add' command\n");
            return;
        }
        string currDir = fs::current_path();
        string fileNames[argc-2];
        if(argc == 3 && string(argv[2]) == ".") {
            addToStaggingArea(currDir,fileNames,0);
            return;
        } else{
            for(int i=2;i<argc;i++){
                fileNames[i-2] = argv[i];
                if(string(argv[i]) == "."){
                    cout<<"Add command does not support both filenames and '.'\n";
                    return;
                }
            }
            addToStaggingArea(currDir,fileNames,argc-2);
        }
    } else if(cmd == "commit"){
        string commitHash;
        if(argc ==2) {
            commitHash = commit("Default commit!");
            if(commitHash.empty()){
                cout << "Failed to commit\n";
                return;
            }else if(commitHash == "exists"){
                cout << "No files to commit\n";
                return;
            }else{
                cout<<"commitHash: "<<commitHash;
                return;
            }
        }else if(argc == 4) {
            if(string(argv[2]) == "-m") {
                commitHash = commit(argv[3]);
                if(commitHash.empty()){
                    cout << "Failed to commit\n";
                    return;
                }else if(commitHash == "exists"){
                    cout << "No files to commit\n";
                    return;
                }else{
                    cout<<"commitHash: "<<commitHash;
                    return;
                }
            } else {
                cout << "Invalid flag" << endl;
                return;
            } 
        } else {
            cout << "Too many arguments for 'commit' command\n";
            return;
        }
    } else if(cmd == "log") {
        if(argc > 2) {
            cout<<("Too many arguments for 'log' command\n");
            return;
        }
        readLogs();
    } else if(cmd == "checkout") {
        if(argc != 3) {
            cout<<("Invalid number of arguments for 'checkout' command\n");
            return;
        }
        string commitHash = argv[2];
        checkout(commitHash);

    } else {
        cout << "Command not found" << endl;
    }
}

int main(int argc, char *argv[]) {
    HOME = fs::current_path();
    home = HOME.substr(HOME.find_last_of("/")+1);
    if (argc <= 1) {
        cerr << ("Too few arguments\n");
        return 1;
    }

    if(argc > 1) {
        string command = argv[1];
        if(command != "init") {
            if(!fs::exists(".mygit")) {
                cout << "mygit repository not initialized!!\n";
            return 0;
            }
        }
        checkCmd(command,argv,argc);      
    }
    return 0;
}