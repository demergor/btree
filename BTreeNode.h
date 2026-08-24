/* Part of SS2026-051024-1 ADS1
   University of Vienna
   Author: Sagar Kale.
   Modified/Implemented by: Jimmy Thien Bao Nguyen
   See main.cpp for credits/attributions.

   NOTE: THE MAIN PURPOSE OF THIS CODE IS DEMONSTRATION OF
   DATA STRUCTURE CONCEPTS. THIS CODE MAY NOT NECESSARILY SHOW BEST SOFTWARE
   ENGINEERING PRACTICES!
*/

#ifndef BTREENODE_H
#define BTREENODE_H

#include <algorithm>
#include <memory>
#include <vector>

class BTreeNode : public std::enable_shared_from_this<BTreeNode> {
  friend class BTree;

private:
  BTreeNode(
    const size_t t_min,
    const size_t t_max,
    const std::vector<int>& keys = {},
    const std::vector<std::shared_ptr<BTreeNode>>& children = {},
    const std::shared_ptr<BTreeNode>& parent = nullptr
  );

  bool is_leaf() const;
  bool overflowed() const;
  bool underflowed() const;
  bool can_lend() const;

  bool contains(const int key) const;
  // @return child node that might hold @param key or nullptr if no child exists
  std::shared_ptr<BTreeNode> child_for(const int key) const;
  /*
  * @return the index at which the separator lies for the two given nodes 
  * or -1 if either the nodes are not both children of this node 
  * or if they are not directly separated by one key
  */
  int separator_idx_for(
    const std::shared_ptr<BTreeNode>&,
    const std::shared_ptr<BTreeNode>&
  ) const;
  // @return the overflowed child (@this being the parent node) or nullptr if nonesuch exists
  std::shared_ptr<BTreeNode> propagant() const;

  // Inserts @param key into @this node and @return the insertion index
  size_t insert(const int key);
  /*
   * Replaces @param key from @this node with an appropriate leaf node's key
   * If no replacement can be found, @param key is simply removed from the node's keys
   *
   * @return the (leaf) node from which a key was removed
   * The returned child node may be in an underflowed state after this operation, which
   * should be handled separately
   */
  std::shared_ptr<BTreeNode> remove(const int key);
  /*
  * Recursively propagates until all overflow has been resolved or root is reached
  * Does NOT create a new root -> might leave the tree with an overflowed root that
  * should be handled separately
  *
  * Should be called on the parent of an overflowed child, not the overflowed child itself
  * No-op when no overflowed child exists
  */
  void propagate();
  /*
   * Rotates or merges with underflowed child (with @this being the parent node) if such exists
   * Should be called on the parent of an underflowed child, not the child itself
   * Might leave @this node in an underflowed state afterwards
   *
   * @return the parent of @this node after merging or rotating 
   * or an expired std::weak_ptr<BTreeNode> if no merging or rotating has been done
   */
  std::weak_ptr<BTreeNode> rotate_or_merge();
  /*
   * Appends appropriate key of @this node into @param underflowed's keys and borrows,
   * as replacement, an appropriate key from @param right / @param left into @this's keys
   *
   * @return true if rotation was successful, false otherwise
   */
  bool rotate_left(
    const std::shared_ptr<BTreeNode>& underflowed,
    const std::shared_ptr<BTreeNode>& right
  );
  bool rotate_right(
    const std::shared_ptr<BTreeNode>& underflowed,
    const std::shared_ptr<BTreeNode>& left
  );
  /*
   * Merges appropriate key of @this node and all of @param sibling's keys and children 
   * into @param underflowed
   */
  void merge_left(
    const std::shared_ptr<BTreeNode>& underflowed,
    const std::shared_ptr<BTreeNode>& sibling
  );
  void merge_right(
    const std::shared_ptr<BTreeNode>& underflowed,
    const std::shared_ptr<BTreeNode>& sibling
  );
  /*
  * Updates @this node's children's parents to be @this node
  * Can be used to synchronize after exchanging children with another node 
  */
  void parent_update();

  const size_t t_min_;
  const size_t t_max_;

  std::vector<int> keys_;
  std::vector<std::shared_ptr<BTreeNode>> children_;
  std::weak_ptr<BTreeNode> parent_;
};

#endif
