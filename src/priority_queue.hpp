#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
		T value;
		Node *left;
		Node *right;
		size_t dist;
		size_t ref_count;

		explicit Node(const T &value_)
			: value(value_), left(NULL), right(NULL), dist(1), ref_count(1) {}

		Node(const T &value_, Node *left_, Node *right_, size_t dist_)
			: value(value_), left(left_), right(right_), dist(dist_), ref_count(1) {}
	};

	Node *root;
	size_t current_size;
	Compare cmp;

	static size_t node_dist(Node *node) {
		return node == NULL ? 0 : node->dist;
	}

	static void add_ref(Node *node) {
		if (node != NULL) ++node->ref_count;
	}

	static void release(Node *node) {
		if (node == NULL) return;
		if (--node->ref_count != 0) return;
		release(node->left);
		release(node->right);
		delete node;
	}

	Node *make_node(const T &value, Node *left, Node *right) {
		if (node_dist(left) < node_dist(right)) {
			Node *tmp = left;
			left = right;
			right = tmp;
		}
		Node *node = new Node(value, left, right, node_dist(right) + 1);
		add_ref(left);
		add_ref(right);
		return node;
	}

	Node *merge_nodes(Node *a, Node *b) {
		if (a == NULL) {
			add_ref(b);
			return b;
		}
		if (b == NULL) {
			add_ref(a);
			return a;
		}
		if (cmp(a->value, b->value)) {
			Node *tmp = a;
			a = b;
			b = tmp;
		}
		Node *merged_right = NULL;
		Node *result = NULL;
		try {
			merged_right = merge_nodes(a->right, b);
			result = make_node(a->value, a->left, merged_right);
			release(merged_right);
			return result;
		} catch (...) {
			release(merged_right);
			throw;
		}
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(NULL), current_size(0), cmp(Compare()) {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other)
		: root(other.root), current_size(other.current_size), cmp(other.cmp) {
		add_ref(root);
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
		release(root);
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		add_ref(other.root);
		release(root);
		root = other.root;
		current_size = other.current_size;
		cmp = other.cmp;
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (root == NULL) throw container_is_empty();
		return root->value;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		Node *single = new Node(e);
		Node *new_root = NULL;
		try {
			new_root = merge_nodes(root, single);
		} catch (...) {
			release(single);
			throw runtime_error();
		}
		release(single);
		release(root);
		root = new_root;
		++current_size;
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (root == NULL) throw container_is_empty();
		Node *new_root = NULL;
		try {
			new_root = merge_nodes(root->left, root->right);
		} catch (...) {
			throw runtime_error();
		}
		release(root);
		root = new_root;
		--current_size;
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
		return current_size;
	}

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const {
		return current_size == 0;
	}

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other || other.root == NULL) return;
		Node *new_root = NULL;
		try {
			new_root = merge_nodes(root, other.root);
		} catch (...) {
			throw runtime_error();
		}
		release(root);
		release(other.root);
		root = new_root;
		current_size += other.current_size;
		other.root = NULL;
		other.current_size = 0;
	}
};

}

#endif