#pragma once

#include <memory>
#include <stack>
#include <string>
#include <unordered_set>
#include <vector>

struct Node;
struct NodeHash
{
	using is_transparent = void;

	size_t operator()(const Node* ptr) const noexcept
	{
		return std::hash<const Node*>{}(ptr);
	}

	size_t operator()(const std::unique_ptr<Node>& ptr) const noexcept
	{
		return (*this)(ptr.get());
	}
};

struct NodeEqual
{
	using is_transparent = void;

	bool operator()(const auto& a, const auto& b) const noexcept
	{
		return get(a) == get(b);
	}

private:
	static const Node* get(const Node* ptr)
	{
		return ptr;
	}

	static const Node* get(const std::unique_ptr<Node>& ptr)
	{
		return ptr.get();
	}
};


struct Term
{
	std::string label;
	std::vector<Term*> children;
	Node* eClass = nullptr;
	bool isVar = false;
	bool isPat = false;
};

struct Node
{
	std::unordered_set<Term*> terms;
	std::vector<Node*> outgoing;
	std::vector<Node*> incoming;
	int time = -1;
	int lowest = -1;
	bool inStack = false;
	std::vector<Node*> scc;
};

class reachabilityGraph
{
public:
	void addEdge(Node* from, Node* to);
	Node* addNode();

private:
	static void markSCC(Node* node, int& time, std::stack<Node*>& stack);
	void collapse(Node* sccRoot);
	void clear(Node* from);
	std::unordered_set<
		std::unique_ptr<Node>,
		NodeHash,
		NodeEqual
	> storage;
};


inline bool rewritesTo(Term* groundA, Term* groundB)
{
	if (!groundA || !groundB || !groundA->eClass || !groundB->eClass)
	{
		return false;
	}

	const auto* target = groundB->eClass;
	std::unordered_set<const Node*> visited{ groundA->eClass };
	std::stack<const Node*> pending;
	pending.push(groundA->eClass);
	while (!pending.empty())
	{
		const auto* node = pending.top();
		pending.pop();
		if (node == target)
		{
			return true;
		}

		for (const auto* next : node->outgoing)
		{
			if (visited.insert(next).second)
			{
				pending.push(next);
			}
		}
	}
	return false;
}


bool reach(Term* subj, Term* pat)
{
	if (!pat->isPat)
	{
		return rewritesTo(subj, pat);
	}

	if (pat->isVar)
	{

	}
}

