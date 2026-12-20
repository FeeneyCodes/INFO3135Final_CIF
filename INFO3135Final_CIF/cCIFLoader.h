#pragma once

// Written by Michael Feeney
// mfeeney (at) fanshawec (dot) ca
// For the INFO-3135 F2026 Final exam make up
// 
// A super basic Crystallographic Information Files (CIF) loader 
// that I used to generate a graph data structure to be used in the exam

#include <string>
#include <vector>
#include <map>

struct sPosition
{
	sPosition() {
		this->x = this->y = this->z = 0.0;
	};
	sPosition(double init)	{
		this->x = this->y = this->z = init;
	}
	sPosition(double initX, double initY, double initZ)	{
		this->x = initX;	this->y = initY;	this->z = initZ;
	}
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
};

struct sChemCompound
{
	std::string formula;
	// If formula is "C3 H7 N O2"
	// map contains {"C",3}{"H",7"}{"N",1}{"O",2}
	// Note: this is the UN-bound compounds
	std::map<std::string /*atom*/, unsigned int /*count*/> mapAtomCount;
	double weight = 0.0;
	std::string id;			// e.g. ALA
	std::string name;		// e.g. ALANINE
	std::string type;		// e.g. "L-PEPTIDE LINKING" 
};

struct sAtom
{
	// -1 means they are not in the crystal, so have no locations stored
	// Like Hydrogen (H) isn't tracked in the crystal
	int id = -1;
	// Periodic table symbol: "C" for carbom, "N" for nitrogen, etc.
	std::string symbol;	
	sPosition positionXYZ;
};

struct sAminoAcid
{
	std::string id;
	std::vector<sAtom> vecAtoms;
	// The location on the connected chain of Amino Acids
	unsigned int sequenceID = 0;
	// The other amino acids bound to this one
	// The sequenceIDs of any connected Amino Acids (often just two)
	std::vector<int> vecConnectedAminoAcidIndexes;
	// Returns the average position of any tracked atoms
	// Approximately where the amino acid is in space
	sPosition getAveragedLocation(bool bRecalculate = false);
	// Average position of all atoms
private:
	sPosition m_averagePosition;
};


class cCIFLoader
{
public:
	bool Load_CIF_File(std::string fileName);

	void setBasePath(std::string basePathWithNoSlash);
	std::string getBasePathWithSlash(void);

	std::string getDataBlockHeader(bool bStrip_data_prefix = true);

	std::string getLastError(bool bAndClear = true);

	// *************************************************************************
	// This gets information about the protien 
	// (returns number of compounds found or zero (0) for none)
	size_t getChemCompoundList(std::vector<sChemCompound>& vecChemCompounds);
	// e.g. returns "ALANINE" from "ALA" (returns empty string if not found)
	std::string getChemCompoundNameFromID(std::string idToFind);
	// e.g. returns "ALA" from "ALANINE" (returns empty string if not found)
	std::string getChemCompoundIDFromName(std::string nameToFind);

	// Gets information of all the atoms in the molecule
	// (returns number of atoms found or zero (0) for none
	size_t getAtomList(std::vector<sAtom>& vecAtoms);
	
	// Gets information of all the amino acids in molecule
	// (returns number found or zero (0) for none)
	size_t getAminoAcidList(std::vector<sAminoAcid>& vecAminoAcids);

	// *************************************************************************

private:
	std::string m_BasePathWithSlash;

	// https://mmcif.wwpdb.org/docs/sw-examples/cpp/html/index.html
	struct sToken
	{
		sToken() {};
		sToken(std::string newStrValue);
		// Used to set the numeric values if appropriate (non-string)
		void processStringType(void);
		std::string strValue;
		double dValue = 0.0f;
		int iValue = 0;
		bool bIsValidDouble = false;
		bool bIsValidInt = false;
		std::string category;	// TODO: 
	};

//	unsigned int m_TokenizeTolines();
	std::vector<std::string> m_vecEntireFileLines;
	// Same, but tokenized
	std::vector<std::vector<sToken>> m_vecEntireFileLinesTokens;

	// This is each 'category' of the file 
	// (the ones after the "#" symbol
	struct sCategory
	{
		std::string name;
		bool bIsLoop = false;
		int numColumns = -1;	// Valid only if it's a "loop_"
		std::vector<std::string> vecColumnNames;
		std::vector<std::vector<sToken>> vecData;
		// Raw lines from file
		std::vector<std::string> vecFileLines;
		// Same, but tokenized
		std::vector<std::vector<sToken>> vecLinesAsTokens;
	};

	// This first line of the file, after "data_"
	std::string m_DataBlockHeader;

	// The categories, in file order
	std::vector<sCategory> m_vecCategories;
	// Same as above, but indexed by category name
	std::map< /*category*/ std::string , 
	          /*details*/  sCategory > m_map_Name_to_Catagories;

	bool m_LoadChemCompounds(void);
	std::vector<sChemCompound> m_vecChemCompounds;
	bool m_FindChemCompound(std::string strCompoundID, sChemCompound& foundCompound);


	bool m_ScanAminoAcidsFromAtomList(void);
	std::vector<sAminoAcid> m_vecAminoAcids;
	std::vector<sAtom> m_vecAtoms;

	bool m_AddHydrogensToAminoAcids(void);
	// Parses the _chem_comp formula, retuning number of atoms
	// "C6 H15 N4 O2" is for ARGININE, for example
	// Map would contain {"C",6"}{"H",15}{"N",4}{"O",2}
	bool m_ParseChemCompFormula(std::string theFormula, std::map<std::string /*atom*/, unsigned int /*count*/>& mapAtomCount);

	std::vector<std::string> m_vecErrors;
};