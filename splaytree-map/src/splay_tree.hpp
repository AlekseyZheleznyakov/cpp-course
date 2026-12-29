#include <optional>
#include <utility>

struct BaseNode {
  BaseNode *left = nullptr;
  BaseNode *right = nullptr;
};

template <typename Key, typename Value> struct MapNode : public BaseNode {
  Key key;
  Value value;

  MapNode(const Key &newKey, const Value &newValue)
      : key(newKey), value(newValue) {}
};

template <typename Key> struct SetNode : public BaseNode {
  Key key;

  SetNode(const Key &newKey) : key(newKey) {}
};

template <typename Key, typename NodeType> class BaseSplayTree {
protected:
  mutable NodeType *root = nullptr;
  std::size_t sizeOfTree = 0;

  BaseSplayTree() = default;

  BaseSplayTree(BaseSplayTree &&other) noexcept
      : root(other.root), sizeOfTree(other.sizeOfTree) {
    other.root = nullptr;
    other.sizeOfTree = 0;
  }

  BaseSplayTree(const BaseSplayTree &other) {
    root = copyRecursion(other.root);
    sizeOfTree = other.sizeOfTree;
  }

  ~BaseSplayTree() { clear(); }

  BaseSplayTree &operator=(const BaseSplayTree &other) {
    clear();
    root = copyRecursion(other.root);
    sizeOfTree = other.sizeOfTree;
    return *this;
  }

  BaseSplayTree &operator=(BaseSplayTree &&other) noexcept {
    clear();
    root = other.root;
    sizeOfTree = other.sizeOfTree;
    other.root = nullptr;
    other.sizeOfTree = 0;
    return *this;
  }

  static void rotateRight(NodeType *&cur) noexcept {
    NodeType *tmp = static_cast<NodeType *>(cur->left);
    cur->left = tmp->right;
    tmp->right = cur;
    cur = tmp;
  }

  static void rotateLeft(NodeType *&cur) noexcept {
    NodeType *tmp = static_cast<NodeType *>(cur->right);
    cur->right = tmp->left;
    tmp->left = cur;
    cur = tmp;
  }

  void splay(const Key &key) const noexcept {
    if (!root)
      return;

    BaseNode first = {};
    BaseNode *leftMax = &first;
    BaseNode *rightMin = &first;
    NodeType *current = root;
    first.left = first.right = nullptr;

    while (true) {
      if (key < current->key) {
        if (!current->left)
          break;
        if (key < static_cast<NodeType *>(current->left)->key) {
          rotateRight(current);
          if (!current->left)
            break;
        }
        rightMin->left = current;
        rightMin = current;
        current = static_cast<NodeType *>(current->left);
      } else if (current->key < key) {
        if (!current->right)
          break;
        if (static_cast<NodeType *>(current->right)->key < key) {
          rotateLeft(current);
          if (!current->right)
            break;
        }
        leftMax->right = current;
        leftMax = current;
        current = static_cast<NodeType *>(current->right);
      } else
        break;
    }
    leftMax->right = current->left;
    rightMin->left = current->right;
    current->left = first.right;
    current->right = first.left;
    root = current;
  }

  void clearRecursion(NodeType *node) noexcept {
    if (!node)
      return;
    clearRecursion(static_cast<NodeType *>(node->left));
    clearRecursion(static_cast<NodeType *>(node->right));
    delete node;
  }

  NodeType *copyRecursion(NodeType *node) {
    if (!node)
      return nullptr;

    NodeType *newNode = nullptr;
    if constexpr (std::is_same_v<NodeType, SetNode<Key>>)
      newNode = new NodeType(node->key);
    else
      newNode = new NodeType(node->key, node->value);

    newNode->left = copyRecursion(static_cast<NodeType *>(node->left));
    newNode->right = copyRecursion(static_cast<NodeType *>(node->right));
    return newNode;
  }

  NodeType *prevNode(const Key &key) const noexcept {
    if (!root)
      return nullptr;

    this->splay(key);
    if (root->key < key)
      return root;
    NodeType *cur = static_cast<NodeType *>(root->left);
    if (!cur)
      return nullptr;
    while (cur->right)
      cur = static_cast<NodeType *>(cur->right);
    return cur;
  }

  NodeType *nextNode(const Key &key) const noexcept {
    if (!root)
      return nullptr;

    this->splay(key);
    if (key < root->key)
      return root;
    NodeType *cur = static_cast<NodeType *>(root->right);
    if (!cur)
      return nullptr;
    while (cur->left)
      cur = static_cast<NodeType *>(cur->left);
    return cur;
  }

  bool equalCheck(const Key &key, const Key &rootKey) const noexcept {
    return !(rootKey < key) && !(key < rootKey);
  }

public:
  bool erase(const Key &key) {
    if (!this->contains(key))
      return false;

    NodeType *left = static_cast<NodeType *>(this->root->left);
    NodeType *right = static_cast<NodeType *>(this->root->right);
    delete this->root;
    if (!left)
      this->root = right;
    else {
      this->root = left;
      this->splay(key);
      this->root->right = right;
    }
    sizeOfTree--;
    return true;
  }

  bool contains(const Key &key) const noexcept {
    if (!root)
      return false;
    this->splay(key);
    return this->equalCheck(key, this->root->key);
  }

  std::size_t size() const noexcept { return sizeOfTree; }

  bool empty() const noexcept { return sizeOfTree == 0; }

  void clear() noexcept {
    clearRecursion(root);
    root = nullptr;
    sizeOfTree = 0;
  }
};

template <typename Key, typename Value = void>
class SplayTree : public BaseSplayTree<Key, MapNode<Key, Value>> {
  using Node = MapNode<Key, Value>;

public:
  SplayTree() = default;

  SplayTree(SplayTree &&other) noexcept
      : BaseSplayTree<Key, Node>(std::move(other)) {}

  SplayTree(const SplayTree &other) : BaseSplayTree<Key, Node>(other) {}

  SplayTree &operator=(const SplayTree &other) {
    BaseSplayTree<Key, Node>::operator=(other);
    return *this;
  }

  SplayTree &operator=(SplayTree &&other) noexcept {
    BaseSplayTree<Key, Node>::operator=(std::move(other));
    return *this;
  }

  bool insert(const Key &key, const Value &value) {
    if (!this->root) {
      this->root = new Node(key, value);
      this->sizeOfTree++;
      return true;
    }
    this->splay(key);
    if (this->equalCheck(key, this->root->key))
      return false;

    Node *newNode = new Node(key, value);
    if (key < this->root->key) {
      newNode->left = this->root->left;
      newNode->right = this->root;
      this->root->left = nullptr;
    } else {
      newNode->right = this->root->right;
      newNode->left = this->root;
      this->root->right = nullptr;
    }
    this->root = newNode;
    this->sizeOfTree++;
    return true;
  }

  bool insert_or_assign(const Key &key, const Value &value) {
    if (!this->root) {
      this->root = new Node(key, value);
      this->sizeOfTree++;
      return true;
    }
    this->splay(key);
    if (this->equalCheck(key, this->root->key)) {
      this->root->value = value;
      return false;
    }

    Node *newNode = new Node(key, value);
    if (key < this->root->key) {
      newNode->left = this->root->left;
      newNode->right = this->root;
      this->root->left = nullptr;
    } else {
      newNode->right = this->root->right;
      newNode->left = this->root;
      this->root->right = nullptr;
    }
    this->root = newNode;
    this->sizeOfTree++;
    return true;
  }

  Value &operator[](const Key &key) {
    if (!this->root) {
      this->root = new Node(key, {});
      this->sizeOfTree++;
      return this->root->value;
    }
    this->splay(key);
    if (this->equalCheck(key, this->root->key))
      return this->root->value;

    Node *newNode = new Node(key, {});
    if (key < this->root->key) {
      newNode->left = this->root->left;
      newNode->right = this->root;
      this->root->left = nullptr;
    } else {
      newNode->right = this->root->right;
      newNode->left = this->root;
      this->root->right = nullptr;
    }
    this->root = newNode;
    this->sizeOfTree++;
    return this->root->value;
  }

  Value *find(const Key &key) {
    if (!this->root)
      return nullptr;
    this->splay(key);
    if (this->equalCheck(key, this->root->key))
      return &(this->root->value);
    return nullptr;
  }

  const Value *find(const Key &key) const {
    if (!this->root)
      return nullptr;
    this->splay(key);
    if (this->equalCheck(key, this->root->key))
      return &(this->root->value);
    return nullptr;
  }

  std::optional<std::pair<Key, Value>> prev(const Key &key) const noexcept {
    if (Node *res = this->prevNode(key))
      return std::pair<Key, Value>{res->key, res->value};
    return std::nullopt;
  }

  std::optional<std::pair<Key, Value>> next(const Key &key) const noexcept {
    if (Node *res = this->nextNode(key))
      return std::pair<Key, Value>{res->key, res->value};
    return std::nullopt;
  }
};

template <typename Key>
class SplayTree<Key, void> : public BaseSplayTree<Key, SetNode<Key>> {
  using Node = SetNode<Key>;

public:
  SplayTree() = default;

  SplayTree(SplayTree &&other) noexcept
      : BaseSplayTree<Key, Node>(std::move(other)) {}

  SplayTree(const SplayTree &other) : BaseSplayTree<Key, Node>(other) {}

  SplayTree &operator=(const SplayTree &other) {
    if (this != &other) {
      BaseSplayTree<Key, Node>::operator=(other);
    }
    return *this;
  }

  SplayTree &operator=(SplayTree &&other) noexcept {
    BaseSplayTree<Key, Node>::operator=(std::move(other));
    return *this;
  }

  bool insert(const Key &key) {
    if (!this->root) {
      this->root = new Node(key);
      this->sizeOfTree++;
      return true;
    }
    this->splay(key);
    if (this->equalCheck(key, this->root->key))
      return false;

    Node *newNode = new Node(key);
    if (key < this->root->key) {
      newNode->left = this->root->left;
      newNode->right = this->root;
      this->root->left = nullptr;
    } else {
      newNode->right = this->root->right;
      newNode->left = this->root;
      this->root->right = nullptr;
    }
    this->root = newNode;
    this->sizeOfTree++;
    return true;
  }

  std::optional<Key> prev(const Key &key) const noexcept {
    if (Node *res = this->prevNode(key))
      return res->key;
    return std::nullopt;
  }

  std::optional<Key> next(const Key &key) const noexcept {
    if (Node *res = this->nextNode(key))
      return res->key;
    return std::nullopt;
  }
};

template <typename Key, typename Value> using SplayMap = SplayTree<Key, Value>;

template <typename Key> using SplaySet = SplayTree<Key, void>;
