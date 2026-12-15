#include "reachabilityGraph.h"

#include <algorithm>
#include <unordered_map>
#include <utility>

void reachabilityGraph::addEdge(Node* from, Node* to)
{
	if (from == to ||
		std::find(from->outgoing.begin(), from->outgoing.end(), to) != from->outgoing.end())
	{
		return;
	}

	from->outgoing.push_back(to);
	to->incoming.push_back(from);
	if (to->outgoing.empty())
	{
		return;
	}

	int time = 0;
	std::stack<Node*> stack;
	markSCC(from, time, stack);
	if (from->scc.size() > 1)
	{
		collapse(from);
	}
	clear(from);
}

Node* reachabilityGraph::addNode()
{
	auto newTerm = std::make_unique<Node>();
	auto* termPtr = newTerm.get();
	storage.insert(std::move(newTerm));
	return termPtr;
}

void reachabilityGraph::normalize()
{
	//markSCC();
	//collapse();
}

void reachabilityGraph::markSCC(Node* node, int& time, std::stack<Node*>& stack)
{
	node->time = node->lowest = time++;
	node->inStack = true;
	stack.push(node);
	for (auto* edge : node->outgoing)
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

void reachabilityGraph::collapse(Node* sccRoot)
{
	if (sccRoot->scc.empty())
	{
		return;
	}

	const std::unordered_set<Node*> members(sccRoot->scc.begin(), sccRoot->scc.end());
	std::vector<Node*> incoming;
	std::vector<Node*> outgoing;
	std::unordered_set<Node*> seenSources;
	std::unordered_set<Node*> seenTargets;

	for (auto* member : sccRoot->scc)
	{
		for (auto* source : member->incoming)
		{
			if (!members.contains(source) && seenSources.insert(source).second)
			{
				incoming.push_back(source);
			}
		}
		for (auto* target : member->outgoing)
		{
			if (!members.contains(target) && seenTargets.insert(target).second)
			{
				outgoing.push_back(target);
			}
		}
	}

	for (auto* member : sccRoot->scc)
	{
		if (member != sccRoot)
		{
			sccRoot->terms.merge(member->terms);
		}
	}
	for (auto* term : sccRoot->terms)
	{
		term->eClass = sccRoot;
	}

	// Replace every edge between an outside node and the SCC with one edge to or from the root.
	const auto isMember = [&members](Node* node) { return members.contains(node); };
	for (auto* source : incoming)
	{
		std::erase_if(source->outgoing, isMember);
		source->outgoing.push_back(sccRoot);
	}
	for (auto* target : outgoing)
	{
		std::erase_if(target->incoming, isMember);
		target->incoming.push_back(sccRoot);
	}
	sccRoot->incoming = std::move(incoming);
	sccRoot->outgoing = std::move(outgoing);

	for (auto* member : sccRoot->scc)
	{
		if (member != sccRoot)
		{
			storage.erase(storage.find(member));
		}
	}
	sccRoot->scc.clear();
}

void reachabilityGraph::clear(Node* from)
{
	std::unordered_set<Node*> visited{ from };
	std::stack<Node*> pending;
	pending.push(from);
	while (!pending.empty())
	{
		auto* node = pending.top();
		pending.pop();
		node->time = -1;
		node->lowest = -1;
		node->inStack = false;
		node->scc.clear();

		for (auto* target : node->outgoing)
		{
			if (visited.insert(target).second)
			{
				pending.push(target);
			}
		}
	}
}
