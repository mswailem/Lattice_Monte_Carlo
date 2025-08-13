#include "Lattice.h"
#include "reactions.h"
#include "IOHandler.h"



int main (int argc, char *argv[]) {
	IOHandler io;
	Lattice l(2, 2, 1, 1);
	Species s(true, 4);
	s.add_reaction(Reaction("Coagulation", coagulation_condition, coagulation_reaction, 1));
	s.add_reaction(Reaction("Hopping", site_restriction, hopping_reaction, 1));
	l.add_species("A", s);
	l.Initialize();
	io.print_lattice(0,l, true);
	return 0;
}
