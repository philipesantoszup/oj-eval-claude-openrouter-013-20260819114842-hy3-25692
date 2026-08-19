/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   /**
    * the internal type of data.
    */
   typedef pair<const Key, T> value_type;

   class const_iterator;

  private:
   /**
    * The internal tree node.
    * data is stored by pointer so that value_type is never default-constructed
    * (some test types do not have a default constructor).
    */
   struct Node {
       value_type *data;
       Node *left;
       Node *right;
       Node *parent;
       int height;
       Node()
           : data(nullptr), left(nullptr), right(nullptr),
             parent(nullptr), height(1) {}
   };

   Node *head;   // sentinel: head->parent = root, head->left = begin, head->right = end
   size_t sz;
   Compare comp;

   /* ---------- height helpers ---------- */
   static int height(Node *x) { return (x == nullptr) ? 0 : x->height; }
   static void update(Node *x) {
       int l = (x->left == nullptr) ? 0 : x->left->height;
       int r = (x->right == nullptr) ? 0 : x->right->height;
       x->height = (l > r ? l : r) + 1;
   }

   /* ---------- in-order navigation (parent pointers + sentinel) ---------- */
   static Node *succ(Node *x, Node *head) {
       if (x->right != nullptr) {
           x = x->right;
           while (x->left != nullptr) x = x->left;
           return x;
       }
       while (x->parent != head && x == x->parent->right) x = x->parent;
       return x->parent;
   }
   static Node *pred(Node *x, Node *head) {
       if (x->left != nullptr) {
           x = x->left;
           while (x->right != nullptr) x = x->right;
           return x;
       }
       while (x->parent != head && x == x->parent->left) x = x->parent;
       return x->parent;
   }

   static Node *minimum(Node *x) {
       while (x->left != nullptr) x = x->left;
       return x;
   }
   static Node *maximum(Node *x) {
       while (x->right != nullptr) x = x->right;
       return x;
   }

   /* ---------- rotations (maintain parent links & root) ---------- */
   void rotateLeft(Node *y) {
       Node *x = y->right;
       Node *t = x->left;
       x->left = y;
       y->right = t;
       if (t != nullptr) t->parent = y;
       Node *p = y->parent;
       x->parent = p;
       y->parent = x;
       if (p == head) head->parent = x;
       else if (p->left == y) p->left = x;
       else p->right = x;
       update(y);
       update(x);
   }
   void rotateRight(Node *y) {
       Node *x = y->left;
       Node *t = x->right;
       x->right = y;
       y->left = t;
       if (t != nullptr) t->parent = y;
       Node *p = y->parent;
       x->parent = p;
       y->parent = x;
       if (p == head) head->parent = x;
       else if (p->left == y) p->left = x;
       else p->right = x;
       update(y);
       update(x);
   }

   /* ---------- AVL rebalancing ---------- */
   void rebalanceAfterInsert(Node *n) {
       Node *cur = n->parent;
       while (cur != head) {
           update(cur);
           int bf = height(cur->left) - height(cur->right);
           if (bf > 1 || bf < -1) {
               if (bf > 1) {
                   if (height(cur->left->left) >= height(cur->left->right))
                       rotateRight(cur);
                   else { rotateLeft(cur->left); rotateRight(cur); }
               } else {
                   if (height(cur->right->right) >= height(cur->right->left))
                       rotateLeft(cur);
                   else { rotateRight(cur->right); rotateLeft(cur); }
               }
               break;  // insertion restores balance at the lowest unbalanced node
           }
           cur = cur->parent;
       }
   }
   void rebalanceAfterDelete(Node *start) {
       Node *cur = start;
       while (cur != head && cur != nullptr) {
           update(cur);
           int bf = height(cur->left) - height(cur->right);
           if (bf > 1 || bf < -1) {
               if (bf > 1) {
                   if (height(cur->left->left) >= height(cur->left->right))
                       rotateRight(cur);
                   else { rotateLeft(cur->left); rotateRight(cur); }
               } else {
                   if (height(cur->right->right) >= height(cur->right->left))
                       rotateLeft(cur);
                   else { rotateRight(cur->right); rotateLeft(cur); }
               }
           }
           cur = cur->parent;
       }
   }

   /* ---------- deep copy / destroy ---------- */
   Node *clone(Node *src, Node *parent) {
       if (src == nullptr) return nullptr;
       Node *n = new Node();
       n->data = new value_type(*(src->data));
       n->parent = parent;
       n->left = clone(src->left, n);
       n->right = clone(src->right, n);
       n->height = src->height;
       return n;
   }
   void destroy(Node *x) {
       if (x == nullptr) return;
       destroy(x->left);
       destroy(x->right);
       delete x->data;
       delete x;
   }

   void refreshEnds() {
       if (sz == 0) {
           head->parent = head; head->left = head; head->right = head;
       } else {
           head->left = minimum(head->parent);
           head->right = maximum(head->parent);
       }
   }

  public:
   class iterator {
      private:
       friend class const_iterator;
       friend class map;
       Node *node;
       Node *head;
      public:
       iterator() : node(nullptr), head(nullptr) {}
       iterator(const iterator &other) : node(other.node), head(other.head) {}
       iterator(Node *n, Node *h) : node(n), head(h) {}

       /**
        * iter++
        */
       iterator operator++(int) {
           iterator tmp(*this);
           ++(*this);
           return tmp;
       }

       /**
        * ++iter
        */
       iterator &operator++() {
           if (node == head) throw invalid_iterator();
           node = succ(node, head);
           return *this;
       }

       /**
        * iter--
        */
       iterator operator--(int) {
           iterator tmp(*this);
           --(*this);
           return tmp;
       }

       /**
        * --iter
        */
       iterator &operator--() {
           if (node == head) {
               // end() -> last element
               if (head->right == head) throw invalid_iterator();
               node = head->right;
               return *this;
           }
           Node *p = pred(node, head);
           if (p == head) throw invalid_iterator();  // was begin()
           node = p;
           return *this;
       }

       /**
        * return the data referenced.
        */
       value_type &operator*() const {
           return *(node->data);
       }

       bool operator==(const iterator &rhs) const {
           return node == rhs.node;
       }

       bool operator==(const const_iterator &rhs) const;

       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       /**
        * for the support of it->first / it->second
        */
       value_type *operator->() const noexcept {
           return node->data;
       }
   };

   class const_iterator {
      private:
       friend class iterator;
       friend class map;
       Node *node;
       Node *head;
      public:
       const_iterator() : node(nullptr), head(nullptr) {}
       const_iterator(const const_iterator &other)
           : node(other.node), head(other.head) {}
       const_iterator(const iterator &other)
           : node(other.node), head(other.head) {}
       const_iterator(Node *n, Node *h) : node(n), head(h) {}

       const_iterator operator++(int) {
           const_iterator tmp(*this);
           ++(*this);
           return tmp;
       }
       const_iterator &operator++() {
           if (node == head) throw invalid_iterator();
           node = succ(node, head);
           return *this;
       }
       const_iterator operator--(int) {
           const_iterator tmp(*this);
           --(*this);
           return tmp;
       }
       const_iterator &operator--() {
           if (node == head) {
               if (head->right == head) throw invalid_iterator();
               node = head->right;
               return *this;
           }
           Node *p = pred(node, head);
           if (p == head) throw invalid_iterator();
           node = p;
           return *this;
       }

       const value_type &operator*() const {
           return *(node->data);
       }

       bool operator==(const const_iterator &rhs) const {
           return node == rhs.node;
       }
       bool operator==(const iterator &rhs) const;

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }
       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       const value_type *operator->() const noexcept {
           return node->data;
       }
   };

   /* out-of-line cross-type comparisons are defined at namespace scope
      after the class, where both nested types are complete. */

   /**
    * default constructor (empty map)
    */
   map() {
       head = new Node();
       head->parent = head;
       head->left = head;
       head->right = head;
       sz = 0;
   }

   /**
    * copy constructor
    */
   map(const map &other) {
       head = new Node();
       head->parent = head;
       head->left = head;
       head->right = head;
       sz = other.sz;
       if (other.head->parent != other.head) {
           head->parent = clone(other.head->parent, head);
           head->left = minimum(head->parent);
           head->right = maximum(head->parent);
       }
   }

   /**
    * assignment operator
    */
   map &operator=(const map &other) {
       if (this == &other) return *this;
       clear();
       sz = other.sz;
       if (other.head->parent != other.head) {
           head->parent = clone(other.head->parent, head);
           head->left = minimum(head->parent);
           head->right = maximum(head->parent);
       }
       return *this;
   }

   /**
    * destructor
    */
   ~map() {
       clear();
       delete head;
   }

   /**
    * access specified element with bounds checking
    */
   T &at(const Key &key) {
       iterator it = find(key);
       if (it == end()) throw index_out_of_bound();
       return (*it).second;
   }

   const T &at(const Key &key) const {
       const_iterator it = find(key);
       if (it == cend()) throw index_out_of_bound();
       return (*it).second;
   }

   /**
    * access specified element, inserting if absent
    */
   T &operator[](const Key &key) {
       Node *cur = head->parent;
       if (cur != head) {
           while (cur != nullptr) {
               if (!comp(key, cur->data->first) && !comp(cur->data->first, key))
                   return cur->data->second;
               if (comp(key, cur->data->first)) cur = cur->left;
               else cur = cur->right;
           }
       }
       value_type v(key, T());
       pair<iterator, bool> res = insert(v);
       return (*res.first).second;
   }

   /**
    * const operator[] behaves like at()
    */
   const T &operator[](const Key &key) const {
       const_iterator it = find(key);
       if (it == cend()) throw index_out_of_bound();
       return (*it).second;
   }

   /**
    * return an iterator to the beginning
    */
   iterator begin() {
       return iterator(head->left, head);
   }

   const_iterator cbegin() const {
       return const_iterator(head->left, head);
   }

   /**
    * return an iterator to the end (past-the-end)
    */
   iterator end() {
       return iterator(head, head);
   }

   const_iterator cend() const {
       return const_iterator(head, head);
   }

   /**
    * checks whether the container is empty
    */
   bool empty() const {
       return sz == 0;
   }

   /**
    * returns the number of elements
    */
   size_t size() const {
       return sz;
   }

   /**
    * clears the contents
    */
   void clear() {
       if (head->parent != head) destroy(head->parent);
       head->parent = head;
       head->left = head;
       head->right = head;
       sz = 0;
   }

   /**
    * insert an element.
    */
   pair<iterator, bool> insert(const value_type &value) {
       if (head->parent == head) {  // empty
           Node *n = new Node();
           n->data = new value_type(value);
           n->parent = head;
           head->parent = n;
           head->left = n;
           head->right = n;
           sz = 1;
           return pair<iterator, bool>(iterator(n, head), true);
       }
       Node *cur = head->parent;
       Node *parent = head;
       while (cur != nullptr) {
           if (!comp(value.first, cur->data->first) &&
               !comp(cur->data->first, value.first)) {
               return pair<iterator, bool>(iterator(cur, head), false);
           }
           parent = cur;
           if (comp(value.first, cur->data->first)) cur = cur->left;
           else cur = cur->right;
       }
       Node *n = new Node();
       n->data = new value_type(value);
       n->parent = parent;
       if (comp(value.first, parent->data->first)) parent->left = n;
       else parent->right = n;
       sz++;
       rebalanceAfterInsert(n);
       refreshEnds();
       return pair<iterator, bool>(iterator(n, head), true);
   }

   /**
    * erase the element at pos.
    */
   void erase(iterator pos) {
       if (pos.node == head) throw invalid_iterator();
       if (pos.head != head) throw invalid_iterator();

       Node *n = pos.node;
       Node *toDelete;
       if (n->left == nullptr || n->right == nullptr) {
           toDelete = n;          // node to physically remove (0 or 1 child)
       } else {
           toDelete = minimum(n->right);  // successor, will be relocated to n
       }

       // Detach toDelete from its current position, replacing it with its
       // single child x.
       Node *x = (toDelete->left != nullptr) ? toDelete->left : toDelete->right;
       Node *p = toDelete->parent;
       if (x != nullptr) x->parent = p;
       if (p == head) head->parent = x;
       else if (p->left == toDelete) p->left = x;
       else p->right = x;

       Node *start = p;  // rebalance starts where the height decreased

       if (toDelete != n) {
           // Two-children case: relocate the successor node (toDelete) into
           // n's position. The node n is removed and freed, so the iterator
           // that pointed to the successor (e.g. erase(it++)) stays valid.
           toDelete->parent = n->parent;
           if (n->parent == head) head->parent = toDelete;
           else if (n->parent->left == n) n->parent->left = toDelete;
           else n->parent->right = toDelete;
           toDelete->left = n->left;
           if (n->left != nullptr) n->left->parent = toDelete;
           toDelete->right = n->right;
           if (n->right != nullptr) n->right->parent = toDelete;
           toDelete->height = n->height;
           if (start == n) start = toDelete;  // n is gone; rebalance from successor
       }

       sz--;
       rebalanceAfterDelete(start);
       refreshEnds();

       // Free the node n (the originally requested element). Its data is the
       // erased element; the successor's data lives on in the relocated node.
       delete n->data;
       delete n;
   }

   /**
    * Returns the number of elements with key equivalent to key (0 or 1).
    */
   size_t count(const Key &key) const {
       if (find(key) != cend()) return 1;
       return 0;
   }

   /**
    * Finds an element with key equivalent to key.
    */
   iterator find(const Key &key) {
       Node *cur = head->parent;
       if (cur == head) return end();
       while (cur != nullptr) {
           if (!comp(key, cur->data->first) && !comp(cur->data->first, key))
               return iterator(cur, head);
           if (comp(key, cur->data->first)) cur = cur->left;
           else cur = cur->right;
       }
       return end();
   }

   const_iterator find(const Key &key) const {
       Node *cur = head->parent;
       if (cur == head) return cend();
       while (cur != nullptr) {
           if (!comp(key, cur->data->first) && !comp(cur->data->first, key))
               return const_iterator(cur, head);
           if (comp(key, cur->data->first)) cur = cur->left;
           else cur = cur->right;
       }
       return cend();
   }
};

/* out-of-line cross-type equality (both nested types are complete here) */
template<class Key, class T, class Compare>
bool map<Key, T, Compare>::iterator::operator==(
    const typename map<Key, T, Compare>::const_iterator &rhs) const {
    return node == rhs.node;
}

template<class Key, class T, class Compare>
bool map<Key, T, Compare>::const_iterator::operator==(
    const typename map<Key, T, Compare>::iterator &rhs) const {
    return node == rhs.node;
}

}

#endif
