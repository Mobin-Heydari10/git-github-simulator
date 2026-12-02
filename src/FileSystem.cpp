#include "FileSystem.h"
#include <stdexcept>
#include <algorithm>

File::File(string fileName) {
    name = fileName;
}

Directory::Directory(string dirName) {
    name = dirName;
}

FileSystem::FileSystem() : root("/") {
    currentPath = "/";
}

vector<string> FileSystem::splitPath(string path) {
    vector<string> parts;
    string part = "";

    for (int i = 0; i < path.length(); i++) {
        if (path[i] == '/') {
            if (part != "") {
                parts.push_back(part);
            }

            part = "";
        }
        else {
            part += path[i];
        }
    }

    if (part != "") {
        parts.push_back(part);
    }

    return parts;
}

string FileSystem::normalizePath(string path) {
    if (path.empty()) {
        throw runtime_error("Path cannot be empty!");
    }

    vector<string> parts;

    if (path[0] != '/') {
        parts = splitPath(currentPath);
    }

    vector<string> tokens = splitPath(path);

    for (int i = 0; i < tokens.size(); i++) {
        if (tokens[i] == ".") {
            continue;
        }

        if (tokens[i] == "..") {
            if (parts.empty()) {
                throw runtime_error("Already in root directory!");
            }

            parts.pop_back();
        }
        else {
            parts.push_back(tokens[i]);
        }
    }

    string result = "/";

    for (int i = 0; i < parts.size(); i++) {
        result += parts[i];

        if (i + 1 < parts.size()) {
            result += "/";
        }
    }

    return result;
}

bool FileSystem::isValidName(string name) {
    if (name.empty() || name == "." || name == "..") {
        return false;
    }

    for (int i = 0; i < name.length(); i++) {
        char c = name[i];

        if (!((c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '.')) {
            return false;
        }
    }

    return true;
}

Directory* FileSystem::findDirectory(string absolutePath) {
    Directory* current = &root;
    vector<string> parts = splitPath(absolutePath);

    for (int i = 0; i < parts.size(); i++) {
        bool found = false;

        for (int j = 0; j < current->directories.size(); j++) {
            if (current->directories[j].name == parts[i]) {
                current = &current->directories[j];
                found = true;
                break;
            }
        }

        if (found == false) {
            return nullptr;
        }
    }

    return current;
}

File* FileSystem::findFile(string absolutePath) {
    vector<string> parts = splitPath(absolutePath);

    if (parts.empty()) {
        return nullptr;
    }

    string fileName = parts.back();
    Directory* current = &root;

    for (int i = 0; i + 1 < parts.size(); i++) {
        bool found = false;

        for (int j = 0; j < current->directories.size(); j++) {
            if (current->directories[j].name == parts[i]) {
                current = &current->directories[j];
                found = true;
                break;
            }
        }

        if (found == false) {
            return nullptr;
        }
    }

    for (int j = 0; j < current->files.size(); j++) {
        if (current->files[j].name == fileName) {
            return &current->files[j];
        }
    }

    return nullptr;
}

void FileSystem::collectFiles(Directory& directory, string path, vector<string>& result) {
    for (int i = 0; i < directory.files.size(); i++) {
        result.push_back(path + "/" + directory.files[i].name);
    }

    for (int i = 0; i < directory.directories.size(); i++) {
        collectFiles(directory.directories[i],
                     path + "/" + directory.directories[i].name,
                     result);
    }
}

void FileSystem::pwd() {
    cout << currentPath << endl;
}

void FileSystem::mkdir(string dirName) {
    if (dirName.empty()) {
        throw runtime_error("Directory name cannot be empty!");
    }

    if (isValidName(dirName) == false) {
        throw runtime_error("Invalid directory name!");
    }

    Directory* current = findDirectory(currentPath);

    if (current == nullptr) {
        throw runtime_error("Current directory not found!");
    }

    for (int i = 0; i < current->directories.size(); i++) {
        if (current->directories[i].name == dirName) {
            throw runtime_error("Directory already exists!");
        }
    }

    for (int i = 0; i < current->files.size(); i++) {
        if (current->files[i].name == dirName) {
            throw runtime_error("A file with this name already exists!");
        }
    }

    current->directories.push_back(Directory(dirName));

    cout << "Directory created successfully." << endl;
}

void FileSystem::cd(string path) {
    string target = normalizePath(path);

    if (findDirectory(target) == nullptr) {
        throw runtime_error("Directory not found!");
    }

    currentPath = target;

    cout << "Directory changed successfully." << endl;
}

void FileSystem::ls() {
    Directory* current = findDirectory(currentPath);

    if (current == nullptr) {
        throw runtime_error("Current directory not found!");
    }

    vector<string> names;

    for (int i = 0; i < current->directories.size(); i++) {
        names.push_back(current->directories[i].name);
    }

    for (int i = 0; i < current->files.size(); i++) {
        names.push_back(current->files[i].name);
    }

    sort(names.begin(), names.end());

    for (int i = 0; i < names.size(); i++) {
        cout << names[i] << endl;
    }
}

void FileSystem::touch(string fileName) {
    if (fileName.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    if (isValidName(fileName) == false) {
        throw runtime_error("Invalid file name!");
    }

    Directory* current = findDirectory(currentPath);

    if (current == nullptr) {
        throw runtime_error("Current directory not found!");
    }

    for (int i = 0; i < current->directories.size(); i++) {
        if (current->directories[i].name == fileName) {
            throw runtime_error("A directory with this name already exists!");
        }
    }

    for (int i = 0; i < current->files.size(); i++) {
        if (current->files[i].name == fileName) {
            return;
        }
    }

    current->files.push_back(File(fileName));

    cout << "File created successfully." << endl;
}

void FileSystem::echo(string fileName, string text, bool append) {
    if (fileName.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    if (isValidName(fileName) == false) {
        throw runtime_error("Invalid file name!");
    }

    Directory* current = findDirectory(currentPath);

    if (current == nullptr) {
        throw runtime_error("Current directory not found!");
    }

    for (int i = 0; i < current->directories.size(); i++) {
        if (current->directories[i].name == fileName) {
            throw runtime_error("Cannot write to a directory!");
        }
    }

    File* file = nullptr;

    for (int i = 0; i < current->files.size(); i++) {
        if (current->files[i].name == fileName) {
            file = &current->files[i];
            break;
        }
    }

    if (file == nullptr) {
        current->files.push_back(File(fileName));
        file = &current->files.back();
    }

    if (append == false) {
        file->lines.clear();
    }

    file->lines.push_back(text);

    cout << "Text added successfully." << endl;
}

void FileSystem::cat(string fileName) {
    if (fileName.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    File* file = findFile(getAbsolutePath(fileName));

    if (file == nullptr) {
        throw runtime_error("File not found!");
    }

    for (int i = 0; i < file->lines.size(); i++) {
        cout << file->lines[i] << endl;
    }
}

void FileSystem::rm(string fileName) {
    if (fileName.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    string absolutePath = getAbsolutePath(fileName);

    if (findDirectory(absolutePath) != nullptr) {
        throw runtime_error("Cannot remove a directory!");
    }

    if (removeFile(absolutePath) == false) {
        throw runtime_error("File not found!");
    }

    cout << "File removed successfully." << endl;
}

string FileSystem::getCurrentPath() {
    return currentPath;
}

string FileSystem::getAbsolutePath(string name) {
    if (currentPath == "/") {
        return "/" + name;
    }

    return currentPath + "/" + name;
}

vector<string> FileSystem::getAllFilePaths() {
    vector<string> result;

    collectFiles(root, "", result);

    sort(result.begin(), result.end());

    return result;
}

bool FileSystem::fileExists(string absolutePath) {
    return findFile(absolutePath) != nullptr;
}

vector<string> FileSystem::getFileContent(string absolutePath) {
    File* file = findFile(absolutePath);

    if (file == nullptr) {
        throw runtime_error("File not found!");
    }

    return file->lines;
}

void FileSystem::setFileContent(string absolutePath, vector<string> content) {
    vector<string> parts = splitPath(absolutePath);

    if (parts.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    Directory* current = &root;

    for (int i = 0; i + 1 < parts.size(); i++) {
        bool found = false;

        for (int j = 0; j < current->directories.size(); j++) {
            if (current->directories[j].name == parts[i]) {
                current = &current->directories[j];
                found = true;
                break;
            }
        }

        if (found == false) {
            current->directories.push_back(Directory(parts[i]));
            current = &current->directories.back();
        }
    }

    string fileName = parts.back();

    for (int j = 0; j < current->files.size(); j++) {
        if (current->files[j].name == fileName) {
            current->files[j].lines = content;
            return;
        }
    }

    File newFile(fileName);
    newFile.lines = content;
    current->files.push_back(newFile);
}

bool FileSystem::removeFile(string absolutePath) {
    vector<string> parts = splitPath(absolutePath);

    if (parts.empty()) {
        return false;
    }

    string fileName = parts.back();
    Directory* current = &root;

    for (int i = 0; i + 1 < parts.size(); i++) {
        bool found = false;

        for (int j = 0; j < current->directories.size(); j++) {
            if (current->directories[j].name == parts[i]) {
                current = &current->directories[j];
                found = true;
                break;
            }
        }

        if (found == false) {
            return false;
        }
    }

    for (int j = 0; j < current->files.size(); j++) {
        if (current->files[j].name == fileName) {
            current->files.erase(current->files.begin() + j);
            return true;
        }
    }

    return false;
}