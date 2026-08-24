#include "BTree.h"

#include <cassert>
#include <stdexcept>

BTree::BTree(const size_t t_min, const size_t t_max) : t_min_ {t_min}, t_max_ {t_max} {
  if (t_min < 2) {
    throw std::runtime_error("Passed t_min too small: " + std::to_string(t_min));
  }

  if (t_max < 2 * t_min - 1) {
    throw std::runtime_error("Passed t_max too small: " + std::to_string(t_max));
  }
}

int BTree::search(const int key) {
  int lvl {0};
  std::shared_ptr<BTreeNode> cur {root_};

  while (cur) {
    if (cur->contains(key)) {
      return lvl;
    }

    cur = cur->child_for(key);
    ++lvl;
  }

  return -1;
}

int BTree::insert(const int key) {
  if (!root_) {
    root_ = std::shared_ptr<BTreeNode> {new BTreeNode {t_min_, t_max_}};
    root_->insert(key);
    return 0;
  }

  std::shared_ptr<BTreeNode> cur {root_};
  while (!cur->is_leaf()) {
    cur = cur->child_for(key);
  }

  assert(cur);
  cur->insert(key);

  if (auto sp {cur->parent_.lock()}) {
    sp->propagate();
  }

  if (root_->overflowed()) {
    std::shared_ptr<BTreeNode> new_root {new BTreeNode {
      t_min_,
      t_max_,
      std::vector<int> {},
      std::vector<std::shared_ptr<BTreeNode>> {root_},
      nullptr
    }};

    root_->parent_ = new_root;
    new_root->propagate();
    root_ = new_root;
  }

  return search(key);
}

int BTree::remove(const int key) {
  int lvl {0};
  std::shared_ptr<BTreeNode> cur {root_};

  while (cur && !cur->contains(key)) {
    cur = cur->child_for(key);
    ++lvl;
  }

  if (!cur) {
    return -1;
  }

  std::shared_ptr<BTreeNode> child {cur->remove(key)};
  if (!child->underflowed()) {
    return lvl;
  }

  if (auto parent {child->parent_.lock()}) {
    parent = parent->rotate_or_merge().lock();
    while (parent) {
      parent = parent->rotate_or_merge().lock();
    }
  }

  if (root_->children_.empty()) {
    return lvl;
  }

  if (root_->keys_.empty()) {
    assert(root_->children_.size() == 1);
    root_ = root_->children_.front();
  }

  return lvl;
}
