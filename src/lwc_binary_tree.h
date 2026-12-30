/* Each balancing implementation instantiates the same link operations with
 * its own node type. No access through an unrelated struct type is needed. */
#if !defined(BST) || !defined(BST_TREE)
#error "Select a binary tree implementation before including this header"
#else

#define BST_NODE struct BST(node)

static BST_NODE* BST(first_node)(BST_NODE* node) {
	while(node->left != NULL) {
		node = node->left;
	}

	return node;
}

static BST_NODE* BST(last_node)(BST_NODE* node) {
	while(node->right != NULL) {
		node = node->right;
	}

	return node;
}

/* Replace the incoming link and leave both sets of child links to the caller. */
static void BST(replace_node)(BST_TREE* self, BST_NODE* node, BST_NODE* replacement) {
	BST_NODE* parent = node->parent;

	if(parent == NULL) {
		self->root = replacement;
	} else if(parent->left == node) {
		parent->left = replacement;
	} else {
		parent->right = replacement;
	}

	if(replacement != NULL)
		replacement->parent = parent;
}

/* Promote a child over its parent, transferring the middle subtree. */
static void BST(rotate_up)(BST_TREE* self, BST_NODE* node) {
	BST_NODE* parent = node->parent;
	BST_NODE* middle;

	BST(replace_node)(self, parent, node);
	if(parent->left == node) {
		middle = node->right;
		parent->left = middle;
		node->right = parent;
	} else {
		middle = node->left;
		parent->right = middle;
		node->left = parent;
	}

	if(middle != NULL)
		middle->parent = parent;

	parent->parent = node;
}

BST_NODE* BST(get_first)(const BST_TREE* self) {
	return self->root == NULL ? NULL : BST(first_node)(self->root);
}

BST_NODE* BST(get_last)(const BST_TREE* self) {
	return self->root == NULL ? NULL : BST(last_node)(self->root);
}

BST_NODE* BST(get_next)(const BST_NODE* node) {
	BST_NODE* parent = node->parent;

	if(node->right != NULL)
		return BST(first_node)(node->right);

	while(parent != NULL && node == parent->right) {
		node = parent;
		parent = node->parent;
	}

	return parent;
}

BST_NODE* BST(get_prev)(const BST_NODE* node) {
	BST_NODE* parent = node->parent;

	if(node->left != NULL)
		return BST(last_node)(node->left);

	while(parent != NULL && node == parent->left) {
		node = parent;
		parent = node->parent;
	}

	return parent;
}

static void BST(link_node)(BST_TREE* self, BST_NODE* parent,
		BST_NODE** link, BST_NODE* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!BST(contains_node)(self, node));
#ifdef LWC_ENABLE_DEBUG_CHECKS
	if(parent == NULL) {
		LWC_DEBUG_ASSERT(link == &self->root);
	} else {
		LWC_DEBUG_ASSERT(BST(contains_node)(self, parent));
		LWC_DEBUG_ASSERT(link == &parent->left || link == &parent->right);
	}

	LWC_DEBUG_ASSERT(*link == NULL);
#endif

	node->parent = parent;
	node->left = NULL;
	node->right = NULL;
	*link = node;
	self->count++;
}

/* The old position of the removed node or its successor is where balance
 * repair starts. A NULL child still needs a parent and a side for AVL. */
struct BST(removal) {
	BST_NODE* parent;
	BST_NODE* child;
	BST_NODE* successor;
	bool left;
};

static struct BST(removal) BST(unlink_node)(BST_TREE* self, BST_NODE* node) {
	struct BST(removal) result;
	BST_NODE* successor;

	LWC_DEBUG_ASSERT(BST(contains_node)(self, node));

	if(node->left == NULL || node->right == NULL) {
		result.parent = node->parent;
		result.left = result.parent != NULL && node == result.parent->left;
		result.child = node->left != NULL ? node->left : node->right;
		result.successor = NULL;
		BST(replace_node)(self, node, result.child);
	} else {
		/* Transplant the successor itself to preserve saved iterators. */
		successor = BST(first_node)(node->right);
		result.successor = successor;
		result.child = successor->right;
		if(successor->parent == node) {
			result.parent = successor;
			result.left = false;
		} else {
			result.parent = successor->parent;
			result.left = true;
			BST(replace_node)(self, successor, result.child);
			successor->right = node->right;
			successor->right->parent = successor;
		}

		BST(replace_node)(self, node, successor);
		successor->left = node->left;
		successor->left->parent = successor;
	}

	node->parent = NULL;
	node->left = NULL;
	node->right = NULL;
	self->count--;
	return result;
}

#undef BST_NODE

#endif
