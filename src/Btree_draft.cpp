#include "Btree_draft.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <utility>

Btree_draft::node::node (bool is_leaf) : is_leaf (is_leaf) {//constructor
}

Btree_draft::Btree_draft (int minDegree): root(nullptr), minDegree(minDegree){//  BTree constructor
    if (minDegree < 2) {//no trees will be created with a minimum degree below 2
        throw std::invalid_argument("minDegree must be at least 2");
    }
}


void Btree_draft::splitsChildren(node* parent, int index) {  //takes a fule child node, divide between two nodes, move its median key into the parent
    node* fullChild = parent->children[index].get();//accesses the full child node

    auto sibling = std::make_unique<node>(fullChild->is_leaf); //makes a sibling
//for calculaing the median position
    const int middleIndex = minDegree - 1;
    const int maxKeys = 2 * minDegree - 1;
    //saves the median key along with the paths
    std::uintmax_t middleKey = fullChild->keys[middleIndex];
    std::vector<std::string> middlePaths = std::move(fullChild->filePaths[middleIndex]);

    for (int i = minDegree; i < maxKeys; i++) {//the upper keys are brought to the sibling
        sibling->keys.push_back(fullChild->keys[i]);
        sibling->filePaths.push_back(std::move(fullChild->filePaths[i]));
    }

    if (!fullChild->is_leaf) {//moves the child pointers
        for (int i = minDegree; i < 2 * minDegree; i++) {
            sibling->children.push_back(std::move(fullChild->children[i]));
        }
        fullChild->children.resize(minDegree);
    }
//resizer for original node
    fullChild->keys.resize(middleIndex);
    fullChild->filePaths.resize(middleIndex);

  //inserts the sibling&median in the parent
    parent->keys.insert(parent->keys.begin() + index, middleKey);
    parent->filePaths.insert(parent->filePaths.begin() + index, std::move(middlePaths));
    parent->children.insert(parent->children.begin() + index + 1, std::move(sibling));


}
void Btree_draft::insertingNotFull(node* currentNode, std::uintmax_t fileSize, const std::string & filePath) {//  the helper that does most of the work for the insertion function below
    int index = static_cast<int>(currentNode->keys.size()) - 1;


    if (currentNode->is_leaf) {

        while (index >= 0 && currentNode->keys[index] > fileSize) {
            index--;
        }

        if (index >= 0 && currentNode->keys[index] == fileSize) {
            currentNode->filePaths[index].push_back(filePath);
            return;
        }

        int insertIndex = index + 1;



        currentNode->keys.insert(currentNode->keys.begin() + insertIndex, fileSize);

        currentNode->filePaths.insert(currentNode->filePaths.begin() + insertIndex, std::vector<std::string>{filePath});

        return;
    }
    while (index >= 0 && currentNode->keys[index] > fileSize) {
        index--;
    }

    if (index >= 0 && currentNode->keys[index] == fileSize) {
        currentNode->filePaths[index].push_back(filePath);
        return;
    }
    int childIndex = index + 1;

    const std::size_t maxKeys = static_cast<std::size_t>(2 * minDegree - 1);

    if (currentNode->children[childIndex]->keys.size() == maxKeys) {
        splitsChildren(currentNode, childIndex);
        if (currentNode->keys[childIndex] == fileSize) {
            currentNode->filePaths[childIndex].push_back(filePath);
            return;
        }
        if (fileSize > currentNode->keys[childIndex]) {
            childIndex++;
        }
    }
    insertingNotFull(currentNode->children[childIndex].get(), fileSize, filePath);
}

void Btree_draft::insert(std::uintmax_t fileSize, const std::string & filePath) {//easy to view this as the insertion function for the btree.
    if (root == nullptr) {
        root = std::make_unique<node>(true);

        root->keys.push_back(fileSize);
        root->filePaths.push_back({filePath});

        return;
    }

    const std::size_t maxKeys = static_cast<std::size_t>(2 * minDegree - 1);

    if (root->keys.size() == maxKeys) {
        auto newRoot = std::make_unique<node>(false);
        newRoot->children.push_back(std::move(root));
        splitsChildren(newRoot.get(), 0);
        root = std::move(newRoot);
    }
    insertingNotFull(root.get(), fileSize, filePath);
}

void Btree_draft::printInOrder(const node *currentNode) const {//for printing the tree using the Inorder tranversal
    if (currentNode == nullptr) {
        return;
    }
    for (std::size_t i = 0; i < currentNode->keys.size(); i++) {
        if (!currentNode->is_leaf) {
            printInOrder(currentNode->children[i].get());
        }
        std::cout << "File size: " << currentNode->keys[i] << std::endl;

        for (const std::string& path : currentNode->filePaths[i]) {
            std::cout << "Path: " << path << std::endl;
        }
    }
    if (!currentNode->is_leaf) {
        printInOrder(currentNode->children.back().get());
    }
}

void Btree_draft::printInOrder() const {
    printInOrder(root.get());
    std::cout << '\n';

}



std::vector<std::string> Btree_draft::searchNode(const node* currentNode, std::uintmax_t fileSize) const {   //the helper function for the below function-basically does a recurively search through the tree
    if (currentNode == nullptr) {
        return {};
    }
    std::size_t index = 0;

    while (index < currentNode->keys.size() && currentNode->keys[index] < fileSize) {
        index++;
    }

    if (index < currentNode->keys.size() && currentNode->keys[index] == fileSize) {
        return currentNode->filePaths[index];
    }

    if (currentNode->is_leaf) {
        return {};
    }
    return searchNode(currentNode->children[index].get(), fileSize);
}


std::vector<std::string> Btree_draft::search(std::uintmax_t fileSize) const { //th public function that calls the helper
        return searchNode(root.get(), fileSize);
}

bool Btree_draft::Nodevalidation(const node* currentNode, const std::uintmax_t* lowerBound, const std::uintmax_t* upperBound, int depth, int& leafDepth, bool isRoot) const {
    if (currentNode == nullptr) {//existing node test
        return false;
    }
    //key limits to be calculate
    const std::size_t keyCount = currentNode->keys.size();
    const std::size_t maxKeys = static_cast<std::size_t>(2 * minDegree - 1);
    const std::size_t minKeys = static_cast<std::size_t>(minDegree - 1);

    if (keyCount > maxKeys) {//for checking max capacity...can't be more than the max # of keys
        return false;
    }

    if (!isRoot && keyCount <minKeys) {//min capacity check.....each non root node is aleast the minimum number of keys
        return false;
    }
    if (isRoot && keyCount == 0) {//checks on the root
        return false;
    }
    if (currentNode->filePaths.size() != keyCount) {//for key/path relationship as each key will have to connect to a collection of paths
        return false;
    }
    for (const auto& paths : currentNode->filePaths) {//to the point each key, has an associated file path
        if (paths.empty()) {
            return false;
        }
    }
    for (std::size_t i = 1; i < keyCount; i++) {//sorted key order test...for keys to be increasing
        if (currentNode->keys[i-1] >= currentNode->keys[i]) {
            return false;

        }
    }
    for (std::size_t i = 0; i < keyCount; i++) {//lower & uper boundaries are checked if the keys are in the right ranges
        if (lowerBound != nullptr && currentNode->keys[i] <= *lowerBound) {
            return false;
        }
        if (upperBound != nullptr && currentNode->keys[i] >= *upperBound) {
            return false;
        }

    }
    if (currentNode->is_leaf) {   //no child pointers for leaves
        if (!currentNode->children.empty()) {
            return false;
        }
        if (leafDepth == -1) {
            leafDepth = depth;
        }
        else if (leafDepth != depth) {//every leave must be same depth
            return false;
        }
        return true;
    }
    if (currentNode->children.size() != keyCount +1) {//focus on interal nodes and how it will have one more child than the # of keys
        return false;
    }
    for (std::size_t i = 0; i < currentNode->children.size(); i++) {// looping through each child and determines whether is exists
        if (currentNode->children[i].get() == nullptr) {
            return false;
        }

        //the finds the child's key range within the permited range
        const std::uintmax_t* childLower = (i == 0) ? lowerBound : &currentNode->keys[i-1];
        const std::uintmax_t* childUpper = (i == keyCount) ? upperBound : &currentNode->keys[i];

        if (!Nodevalidation(currentNode->children[i].get(),childLower, childUpper, depth+1, leafDepth, false)) {
            return false; //prints 0 if at least one check was failed
        }
    }
    return true;//prints 1 if everything passes
}

bool Btree_draft::validator() const {//the  public function that calls the above helper for the overal test of validation
    if (root == nullptr) {
        return true;
    }

    int leafDepth = -1;

    return Nodevalidation(root.get(), nullptr, nullptr, 0, leafDepth, true);
}



