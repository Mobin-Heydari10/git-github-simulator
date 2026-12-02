#include "Commit.h"

Commit::Commit(int commitId, string commitMessage,
               string commitAuthor, string commitTime,
               int parentCommitId) {

    id = commitId;
    message = commitMessage;
    author = commitAuthor;
    timestamp = commitTime;
    parentId = parentCommitId;
    secondParentId = 0;
    snapshot.clear();
}

Commit::Commit(int commitId, string commitMessage,
               string commitAuthor, string commitTime,
               int parentCommitId,
               vector<StagedFile> files) {

    id = commitId;
    message = commitMessage;
    author = commitAuthor;
    timestamp = commitTime;
    parentId = parentCommitId;
    secondParentId = 0;
    snapshot = files;
}

Commit::Commit(int commitId, string commitMessage,
               string commitAuthor, string commitTime,
               int parentCommitId,
               int secondParentCommitId,
               vector<StagedFile> files) {

    id = commitId;
    message = commitMessage;
    author = commitAuthor;
    timestamp = commitTime;
    parentId = parentCommitId;
    secondParentId = secondParentCommitId;
    snapshot = files;
}

int Commit::getId() {
    return id;
}

string Commit::getMessage() {
    return message;
}

string Commit::getAuthor() {
    return author;
}

string Commit::getTimestamp() {
    return timestamp;
}

int Commit::getParentId() {
    return parentId;
}

int Commit::getSecondParentId() {
    return secondParentId;
}

vector<StagedFile> Commit::getSnapshot() {
    return snapshot;
}