#include "reachabilityGraph.h"

#include <algorithm>
#include <unordered_map>
#include <utility>

void reachabilityGraph::addEdge(Node* from, Node* to)
{
	from->edges.push_back(to);
	if (!to->edges.empty())
	{
		collapse();
	}
}

Node* reachabilityGraph::addNode()
{
	storage.push_back(std::make_unique<Node>());
	return storage.back().get();
}

void reachabilityGraph::normalize()
{
	markSCC();
	collapse();
}

void reachabilityGraph::markSCC(Node* node, int& time, std::stack<Node*>& stack)
{
	node->time = node->lowest = time++;
	node->inStack = true;
	stack.push(node);
	for (auto* edge : node->edges)
	{
		if (edge->time != -1)
		{
			//enters already processed scc or closes the loop for scc in the stack
			if (edge->inStack)
			{
				//closes loop with some element in stack
				node->lowest = std::min(edge->lowest, node->lowest);
			}
		}
		else
		{
			markSCC(edge, time, stack);
			node->lowest = std::min(edge->lowest, node->lowest);
		}
	}
	if (node->time == node->lowest)
	{
		//root node finished
		while (true)
		{
			auto top = stack.top();
			stack.pop();
			top->inStack = false;
			top->lowest = node->lowest;
			node->scc.push_back(top);
			if (top == node)
			{
				break;
			}
		}
	}
}

void reachabilityGraph::markSCC()
{
	int time = 0;
	std::stack<Node*> stack;
	for (auto& node : storage)
	{
		if (node->time == -1)
		{
			markSCC(node.get(), time, stack);
		}
	}
}

void reachabilityGraph::collapse()
{
	std::unordered_map<int, Node*> roots;
	for (const auto& node : storage)
	{
		if (node->time == node->lowest)
		{
			roots.emplace(node->time, node.get());
		}
	}

	for (const auto& root : storage)
	{
		if (root->scc.empty())
		{
			continue;
		}

		std::vector<Node*> edges;
		std::unordered_set<Node*> seenTargets;
		for (auto* member : root->scc)
		{
			if (member != root.get())
			{
				root->terms.merge(member->terms);
			}
			for (const auto* edge : member->edges)
			{
				auto* target = roots.at(edge->lowest);
				if (target != root.get() && seenTargets.insert(target).second)
				{
					edges.push_back(target);
				}
			}
		}
		root->edges = std::move(edges);
		root->scc.clear();
	}

	std::erase_if(storage, [](const auto& node)
		{
			return node->time != node->lowest;
		});

	for (const auto& node : storage)
	{
		for (auto* term : node->terms)
		{
			term->eClass = node.get();
		}
		node->time = -1;
		node->lowest = -1;
	}
}
