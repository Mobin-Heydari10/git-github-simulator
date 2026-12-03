#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include "FileSystem.h"

#include "Commit.h"
#include "Branch.h"
using namespace std;

class Repository {
private:
    bool initialized;
    string userName;
    string userEmail;
    string repoRoot;

    vector<StagedFile> stagingArea;
    vector<Commit> commits;

    int nextCommitId;
    int headCommitId;

    vector<Branch> branches;
    string currentBranchName;

    bool detachedHead;

    bool mergeInProgress;
    int mergeTargetId;
    vector<string> unresolvedFiles;

    vector<StagedFile> getCommitSnapshot(int commitId);
    bool hasStagedChanges();
    bool hasModifiedChanges(FileSystem& fileSystem);
    bool hasUntrackedFiles(FileSystem& fileSystem);
    bool hasUntrackedConflict(FileSystem& fileSystem, vector<StagedFile> targetSnapshot);
    void restoreSnapshot(FileSystem& fileSystem, vector<StagedFile> targetSnapshot);
    string currentTimeString();
    void setCurrentBranchCommit(int commitId);
    vector<int> getAncestors(int commitId);
    bool isInsideRepo(string absolutePath);
    string toRepoPath(string absolutePath);
    string toAbsPath(string repoPath);
    string makeRepoPath(FileSystem& fileSystem, string name);
    vector<string> getWorkspaceFiles(FileSystem& fileSystem);
    void stageFile(string repoPath, vector<string> content);
    void markResolved(string repoPath);

public:
    Repository();

    void config(string key, string value);
    string getUserName();
    string getUserEmail();

    void init(FileSystem& fileSystem);

    void add(string name, FileSystem& fileSystem);
    void reset(string name, FileSystem& fileSystem);

    vector<StagedFile> getStagingArea();

    void commit(string message, FileSystem& fileSystem);

    vector<Commit> getCommits();
    int getHeadCommitId();

    void status(FileSystem& fileSystem);
    void log();

    void branch(string name = "");
    void deleteBranch(string name);
    vector<Branch> getBranches();
    void checkout(string branchName, FileSystem& fileSystem);
    void checkout(int commitId, FileSystem& fileSystem);

    void diff(string name, FileSystem& fileSystem);
    void merge(string branchName, FileSystem& fileSystem);
};

#endif