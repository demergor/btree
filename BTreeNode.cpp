#include "BTreeNode.h"

#include <algorithm>
#include <cassert>
#include <stdexcept>

BTreeNode::BTreeNode(
  const size_t t_min,
  const size_t t_max,
  const std::vector<int>& keys,
  const std::vector<std::shared_ptr<BTreeNode>>& children,
  const std::shared_ptr<BTreeNode>& parent
) 
  : t_min_ {t_min}
  , t_max_ {t_max} 
  , keys_ {keys}
  , children_ {children}
  , parent_ {parent}
{
  if (t_min < 2) {
    throw std::runtime_error("Passed t_min too small: " + std::to_string(t_min));
  }

  if (t_max < 2 * t_min - 1) {
    throw std::runtime_error("Passed t_max too small: " + std::to_string(t_max));
  }
}

bool BTreeNode::is_leaf() const {
  return children_.empty();
}

bool BTreeNode::overflowed() const {
  return keys_.size() + 1 > t_max_;
}

bool BTreeNode::underflowed() const {
  return keys_.size() + 1 < t_min_;
}

bool BTreeNode::can_lend() const {
  return keys_.size() + 1 > t_min_;
}

bool BTreeNode::contains(const int key) const {
  return std::binary_search(keys_.begin(), keys_.end(), key);
}

std::shared_ptr<BTreeNode> BTreeNode::child_for(const int key) const {
  assert(is_leaf() || keys_.size() == children_.size() - 1);
  if (is_leaf() || keys_.empty()) {
    return nullptr;
  }

  for (size_t i {0}; i < keys_.size(); ++i) {
    if (keys_[i] >= key) {
      return children_[i];
    }
  }

  return children_.back();
}

int BTreeNode::separator_idx_for(
  const std::shared_ptr<BTreeNode>& m,
  const std::shared_ptr<BTreeNode>& n
) const {
  auto m_it {std::find_if(
    children_.begin(),
    children_.end(),
    [&m](const auto& cur) {
      return cur == m;
    }
  )};
  auto n_it {std::find_if(
    children_.begin(),
    children_.end(),
    [&n](const auto& cur) {
      return cur == n;
    }
  )};

  if (m_it == children_.end() || n_it == children_.end()) {
    return -1;
  }

  const auto dist {std::abs(m_it - n_it)};
  if (dist != 1) {
    return -1;
  }

  return std::min(m_it, n_it) - children_.begin();
}

std::shared_ptr<BTreeNode> BTreeNode::propagant() const {
  auto prop_it {std::find_if(
    children_.begin(),
    children_.end(),
    [](const auto& child) {
      return child->overflowed();
    }
  )};
  
  return prop_it == children_.end() ? nullptr : *prop_it;
}

size_t BTreeNode::insert(const int key) {
  if (keys_.empty()) {
    keys_.emplace_back(key);
    return 0;
  }

  for (size_t i {0}; i < keys_.size(); ++i) {
    if (keys_[i] > key) {
      keys_.insert(keys_.begin() + i, key);
      return i;
    }
  }

  keys_.emplace_back(key);
  return keys_.size() - 1;
}

std::shared_ptr<BTreeNode> BTreeNode::remove(const int key) {
  const auto& key_it {std::find(keys_.begin(), keys_.end(), key)};
  assert(key_it != keys_.end());

  if (is_leaf()) {
    keys_.erase(key_it);
    return shared_from_this();
  }

  const size_t key_idx {static_cast<size_t>(key_it - keys_.begin())};
  std::shared_ptr<BTreeNode> cur {children_[key_idx + 1]};

  while (!cur->is_leaf()) {
    cur = cur->children_.front();
  }

  *key_it = *cur->keys_.begin();
  cur->keys_.erase(cur->keys_.begin());

  return cur;
}

void BTreeNode::propagate() {
  if (is_leaf()) {
    return;
  }
  
  std::shared_ptr<BTreeNode> prop {propagant()};
  if (!prop) {
    return;
  }

  size_t prop_idx {prop->keys_.size() / 2};
  size_t split_idx {(prop->children_.size() + 1) / 2};

  std::shared_ptr<BTreeNode> left {new BTreeNode {
    t_min_,
    t_max_,
    std::vector<int> {
      prop->keys_.begin(),
      prop->keys_.begin() + prop_idx
    },
    prop->is_leaf() 
      ? std::vector<std::shared_ptr<BTreeNode>> {}
      : std::vector<std::shared_ptr<BTreeNode>> {
        prop->children_.begin(),
        prop->children_.begin() + split_idx
      },
    shared_from_this()
  }};

  std::shared_ptr<BTreeNode> right {new BTreeNode {
    t_min_,
    t_max_,
    std::vector<int> {
      prop->keys_.begin() + prop_idx + 1,
      prop->keys_.end()
    },
    prop->is_leaf() 
      ? std::vector<std::shared_ptr<BTreeNode>> {}
      : std::vector<std::shared_ptr<BTreeNode>> {
        prop->children_.begin() + split_idx,
        prop->children_.end()
      },
    shared_from_this()
  }};

  left->parent_update();
  right->parent_update();

  const size_t ins_idx {insert(prop->keys_[prop_idx])};
  prop->keys_.erase(prop->keys_.begin() + prop_idx);

  assert(!children_.empty());
  children_[ins_idx] = right;
  children_.insert(children_.begin() + ins_idx, left);

  if (auto sp {parent_.lock()}) {
    sp->propagate();
  }
}

std::weak_ptr<BTreeNode> BTreeNode::rotate_or_merge() {
  if (is_leaf()) {
    return std::weak_ptr<BTreeNode>();
  }

  auto child_it {std::find_if(
    children_.begin(),
    children_.end(),
    [](const auto& child) {
      return child->underflowed();
    }
  )};

  if (child_it == children_.end()) {
    return std::weak_ptr<BTreeNode>();
  }

  auto left_it {child_it - 1};
  if (left_it >= children_.begin() && left_it < children_.end()) {
    if (!rotate_right(*child_it, *left_it)) {
      merge_right(*child_it, *left_it);
    }

    return parent_;
  }

  // If there is no left sibling, there must be a right one
  assert((child_it + 1) >= children_.begin() && (child_it + 1) < children_.end()); 
  auto& right_sibling {*(child_it + 1)};

  if (!rotate_left(*child_it, right_sibling)) {
    merge_left(*child_it, right_sibling);
  }

  return parent_;
}

bool BTreeNode::rotate_left(
  const std::shared_ptr<BTreeNode>& underflowed,
  const std::shared_ptr<BTreeNode>& right
) {
  if (!right->can_lend()) {
    return false;
  }

  assert(!keys_.empty());
  int sep_idx {separator_idx_for(underflowed, right)};
  assert(sep_idx >= 0);

  underflowed->keys_.emplace_back(keys_[sep_idx]);
  keys_[sep_idx] = right->keys_.front();
  right->keys_.erase(right->keys_.begin());

  if (right->is_leaf()) {
    assert(underflowed->is_leaf());
    return true;
  }

  underflowed->children_.emplace_back(right->children_.front());
  right->children_.erase(right->children_.begin());
  underflowed->parent_update();

  return true;
}

bool BTreeNode::rotate_right(
  const std::shared_ptr<BTreeNode>& underflowed,
  const std::shared_ptr<BTreeNode>& left
) {
  if (!left->can_lend()) {
    return false;
  }

  assert(!keys_.empty());
  int sep_idx {separator_idx_for(underflowed, left)};
  assert(sep_idx >= 0);

  underflowed->keys_.insert(underflowed->keys_.begin(), keys_[sep_idx]);
  keys_[sep_idx] = left->keys_.back();
  left->keys_.pop_back();

  if (left->is_leaf()) {
    assert(underflowed->is_leaf());
    return true;
  }

  underflowed->children_.insert(underflowed->children_.begin(), left->children_.back());
  left->children_.pop_back();
  underflowed->parent_update();

  return true;
}

void BTreeNode::merge_left(
  const std::shared_ptr<BTreeNode>& underflowed,
  const std::shared_ptr<BTreeNode>& right
) {
  int sep_idx {separator_idx_for(underflowed, right)};
  assert(sep_idx != -1);

  underflowed->keys_.reserve(right->keys_.size() + 1);
  underflowed->children_.reserve(right->children_.size());

  underflowed->keys_.emplace_back(keys_[sep_idx]);
  keys_.erase(keys_.begin() + sep_idx);

  std::copy(
    right->keys_.begin(),
    right->keys_.end(),
    std::back_inserter(underflowed->keys_)
  );
  std::copy(
    right->children_.begin(),
    right->children_.end(),
    std::back_inserter(underflowed->children_)
  );

  const auto right_it {std::find_if(
    children_.begin(),
    children_.end(),
    [&right](const auto& cur) { 
      return cur == right; 
    }
  )};

  assert(right_it != children_.end());
  children_.erase(right_it);

  for (const auto& child : children_) {
    child->parent_update();
  }
}

void BTreeNode::merge_right(
  const std::shared_ptr<BTreeNode>& underflowed,
  const std::shared_ptr<BTreeNode>& left
) {
  int sep_idx {separator_idx_for(underflowed, left)};
  assert(sep_idx != -1);

  underflowed->keys_.reserve(left->keys_.size() + 1);
  underflowed->children_.reserve(left->children_.size());

  underflowed->keys_.insert(underflowed->keys_.begin(), keys_[sep_idx]);
  keys_.erase(keys_.begin() + sep_idx);

  underflowed->keys_.insert(
    underflowed->keys_.begin(),
    left->keys_.begin(),
    left->keys_.end()
  );
  underflowed->children_.insert(
    underflowed->children_.begin(),
    left->children_.begin(),
    left->children_.end()
  );

  const auto left_it {std::find_if(
    children_.begin(),
    children_.end(),
    [&left](const auto& cur) { 
      return cur == left; 
    }
  )};

  assert(left_it != children_.end());
  children_.erase(left_it);

  for (const auto& child : children_) {
    child->parent_update();
  }
}

void BTreeNode::parent_update() {
  const auto self_sp {shared_from_this()};
  std::for_each(
    children_.begin(),
    children_.end(),
    [&self_sp](const auto& child_sp) {
      child_sp->parent_ = self_sp; 
    }
  );
}
