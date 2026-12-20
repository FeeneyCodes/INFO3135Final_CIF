#include <iostream>
#include "cCIFLoader.h"

int main(int argc, char* argv[])
{

	cCIFLoader* pCIF = new cCIFLoader();

	pCIF->setBasePath("Protiens/Fasciclin-like arabinogalactan protein 12");
	if ( ! pCIF->Load_CIF_File("AF-Q8LEE9-F1-model_v6 (mmCIF).cif") )
	{
		std::cout << "Didn't load file because: " << pCIF->getLastError() << std::endl;
	}




	// Please replace the code below with your code. 



	// ***********************************************************************
	// Getting some data out of this thing
	std::vector<sAminoAcid> vecAminoAcids;
	size_t numAAs = pCIF->getAminoAcidList(vecAminoAcids);
	std::cout << "There are " << vecAminoAcids.size() << " amino acids in this molecule\n" << std::endl;



	std::vector<sAtom> vecAtoms;
	size_t numAtoms = pCIF->getAtomList(vecAtoms);
	std::cout << "There are " << vecAtoms.size() << " atoms in this molecule\n" << std::endl;

	std::cout << "Here's the details of the first few amino acids:\n" << std::endl;

	for (size_t AAindex = 0; AAindex < 5; AAindex++)
	{
		sAminoAcid& curAA = vecAminoAcids[AAindex];

		std::cout
			<< curAA.id
			<< " (or " << pCIF->getChemCompoundNameFromID(curAA.id) << ") "
			" is at location " << curAA.sequenceID 
			<< " with the following atoms:" << std::endl;
		for (sAtom curAtom : curAA.vecAtoms)
		{
			std::cout << "\t"
				<< curAtom.id << ":" << curAtom.symbol
				<< " @ " << curAtom.positionXYZ.x << ", " << curAtom.positionXYZ.y << ", " << curAtom.positionXYZ.z << std::endl;
		}

		std::cout << "\tThis Amino acid is connected to the following Amino Acids in the molecule:" << std::endl;
		for (int sequenceID : curAA.vecConnectedAminoAcidIndexes)
		{
			std::cout << "\t\t" << "sequenceID: " << sequenceID << std::endl;
		}

		std::cout << std::endl;
	}//for (size_t AAindex

	// ***********************************************************************





	return 0;
}
