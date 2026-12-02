#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <iostream>
#include <string>
#include <vector>
using namespace std;

class File {
public:
    string name;
    vector<string> lines;

    File(string fileName);
};

class Directory {
public:
    string name;
    vector<File> files;
    vector<Directory> directories;

    Directory(string dirName);
};

class FileSystem {
private:
    Directory root;
    string currentPath;

    vector<string> splitPath(string path);
    string normalizePath(string path);
    bool isValidName(string name);
    Directory* findDirectory(string absolutePath);
    File* findFile(string absolutePath);
    void collectFiles(Directory& directory, string path, vector<string>& result);

public:
    FileSystem();

    void pwd();
    void mkdir(string dirName);
    void cd(string path);
    void ls();
    void touch(string fileName);
    void echo(string fileName, string text, bool append);
    void cat(string fileName);
    void rm(string fileName);

    string getCurrentPath();
    string getAbsolutePath(string name);
    vector<string> getAllFilePaths();
    bool fileExists(string absolutePath);
    vector<string> getFileContent(string absolutePath);
    void setFileContent(string absolutePath, vector<string> content);
    bool removeFile(string absolutePath);
};

#endif