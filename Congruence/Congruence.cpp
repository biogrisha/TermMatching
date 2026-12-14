#include "reachabilityGraph.h"

int main()
{
	reachabilityGraph graph;
	auto* a = graph.addNode();
	auto* b = graph.addNode();
	auto* c = graph.addNode();
	auto* d = graph.addNode();
	graph.addNode();

	a->edges = { b };
	b->edges = { c };
	c->edges = { d };
	d->edges = { b };

	graph.normalize();
}
