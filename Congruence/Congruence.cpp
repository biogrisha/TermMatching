#include "reachabilityGraph.h"

int main()
{
	reachabilityGraph graph;
	auto* a = graph.addNode();
	auto* b = graph.addNode();
	auto* c = graph.addNode();
	auto* d = graph.addNode();
	graph.addNode();

	a->outgoing = { b };
	b->outgoing = { c };
	c->outgoing = { d };
	d->outgoing = { b };

	graph.normalize();
}
