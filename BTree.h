/* Part of SS2026-051024-1 ADS1
   University of Vienna
   Author: Sagar Kale.
   Modified/Implemented by: Jimmy Thien Bao Nguyen
   See main.cpp for credits/attributions.

   NOTE: THE MAIN PURPOSE OF THIS CODE IS DEMONSTRATION OF
   DATA STRUCTURE CONCEPTS. THIS CODE MAY NOT NECESSARILY SHOW BEST SOFTWARE
   ENGINEERING PRACTICES!
*/

#ifndef BTREE_H
#define BTREE_H

#include "BTreeNode.h"

class BTree {
public:
  BTree(const size_t t_min, const size_t t_max);

  // returns the level number of the node where key belongs, -1 if not found
  int search(const int key);
  // returns the level number of the node where key was inserted
  int insert(const int key);
  // returns the level number of the node where key was removed from
  int remove(const int key);

private:
  const size_t t_min_;
  const size_t t_max_;

  std::shared_ptr<BTreeNode> root_;
};

#endif
