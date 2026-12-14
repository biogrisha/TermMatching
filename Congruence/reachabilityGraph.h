#pragma once

#include <memory>
#include <stack>
#include <string>
#include <unordered_set>
#include <vector>

struct Node;

struct Term
{
	std::string label;
	std::vector<Term*> children;
	Node* eClass = nullptr;
};

struct Node
{
	std::unordered_set<Term*> terms;
	std::vector<Node*> edges;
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
	void normalize();

private:
	static void markSCC(Node* node, int& time, std::stack<Node*>& stack);
	void markSCC();
	void collapse();

	std::vector<std::unique_ptr<Node>> storage;
};
