#pragma once
#include <iostream>
using namespace std;

struct BSTNode {
    int patientID;
    BSTNode* left;
    BSTNode* right;

    BSTNode(int id) {
        patientID = id;
        left = NULL;
        right = NULL;
    }
};

class BST {
private:
    BSTNode* root;

    BSTNode* insertNode(BSTNode* current, int id) {
        if (current == NULL) {
            return new BSTNode(id);
        }

        if (id < current->patientID) {
            current->left = insertNode(current->left, id);
        }
        else if (id > current->patientID) {
            current->right = insertNode(current->right, id);
        }
        else {
            cout << "Patient ID already exists in BST." << endl;
        }

        return current;
    }

    bool searchNode(BSTNode* current, int id) {
        if (current == NULL) {
            return false;
        }

        if (current->patientID == id) {
            return true;
        }

        if (id < current->patientID) {
            return searchNode(current->left, id);
        }

        return searchNode(current->right, id);
    }

    void inorderNode(BSTNode* current) {
        if (current == NULL) {
            return;
        }

        inorderNode(current->left);

        cout << current->patientID << " ";

        inorderNode(current->right);
    }

    BSTNode* findMinimum(BSTNode* current) {
        while (current->left != NULL) {
            current = current->left;
        }

        return current;
    }

    BSTNode* deleteNode(BSTNode* current, int id) {
        if (current == NULL) {
            return NULL;
        }

        if (id < current->patientID) {
            current->left = deleteNode(current->left, id);
        }
        else if (id > current->patientID) {
            current->right = deleteNode(current->right, id);
        }
        else {

            // Case 1: No child
            if (current->left == NULL &&
                current->right == NULL) {

                delete current;
                return NULL;
            }

            // Case 2: Only right child
            else if (current->left == NULL) {
                BSTNode* temp = current->right;
                delete current;
                return temp;
            }

            // Case 2: Only left child
            else if (current->right == NULL) {
                BSTNode* temp = current->left;
                delete current;
                return temp;
            }

            // Case 3: Two children
            else {
                BSTNode* temp = findMinimum(current->right);

                current->patientID = temp->patientID;

                current->right =
                    deleteNode(current->right, temp->patientID);
            }
        }

        return current;
    }

    void destroyTree(BSTNode* current) {
        if (current == NULL) {
            return;
        }

        destroyTree(current->left);
        destroyTree(current->right);

        delete current;
    }

public:
    BST() {
        root = NULL;
    }

    void insert(int id) {
        root = insertNode(root, id);
    }

    bool search(int id) {
        return searchNode(root, id);
    }

    void remove(int id) {
        if (!search(id)) {
            cout << "Patient ID not found in BST." << endl;
            return;
        }

        root = deleteNode(root, id);

        cout << "Patient ID removed from BST." << endl;
    }

    void inorder() {
        if (root == NULL) {
            cout << "BST is empty." << endl;
            return;
        }

        cout << "Patient IDs in ascending order: ";

        inorderNode(root);

        cout << endl;
    }

    ~BST() {
        destroyTree(root);
    }
};