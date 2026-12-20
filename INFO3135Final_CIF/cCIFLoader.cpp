#include "cCIFLoader.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdlib.h>
#include <algorithm>

// Written by Michael Feeney
// mfeeney (at) fanshawec (dot) ca
// For the INFO-3135 F2026 Final exam make up


cCIFLoader::sToken::sToken(std::string newStrValue)
{
	this->strValue = newStrValue;
}

// Used to set the numeric values if appropriate (non-string)
void cCIFLoader::sToken::processStringType(void)
{
	this->bIsValidDouble = false;
	this->bIsValidInt = false;

	// Is it a valid double?
	char* endptr = NULL;
	this->dValue = strtod(this->strValue.c_str(), &endptr);

	// Did it parse it?
	if (*endptr == '\0') 
	{	
		// Yup
		this->bIsValidDouble = true;
	}

	// Is it a valid int?
	endptr = NULL;
	this->iValue = strtol(this->strValue.c_str(), &endptr, 10);

	if ( errno != ERANGE		// No overflow
		 && *endptr == '\0')	// Did parse something
	{
		// We're good
		this->bIsValidInt = true;
	}

	return;
}

sPosition sAminoAcid::getAveragedLocation(bool bRecalculate /*=false*/)
{
	if (bRecalculate)
	{
		// Go through all the atoms and get the average XYZ position
		this->m_averagePosition = sPosition(0.0);

		unsigned int totalAtomsTracked = 0;
		for (sAtom curAtom : this->vecAtoms)
		{
			// Does this atom have locations saved?
			if (curAtom.id > 0)
			{
				totalAtomsTracked++;
				this->m_averagePosition.x += curAtom.positionXYZ.x;
				this->m_averagePosition.y += curAtom.positionXYZ.y;
				this->m_averagePosition.z += curAtom.positionXYZ.z;
			}
		}
		this->m_averagePosition.x /= (double)totalAtomsTracked;
		this->m_averagePosition.y /= (double)totalAtomsTracked;
		this->m_averagePosition.z /= (double)totalAtomsTracked;
	}
	return this->m_averagePosition;
}

bool cCIFLoader::Load_CIF_File(std::string fileName)
{
	std::string fileWithPath = this->m_BasePathWithSlash + fileName;
	std::ifstream mmCIFFile(fileWithPath.c_str());
	if ( ! mmCIFFile.is_open() )
	{
		this->m_vecErrors.push_back("Can't open >" + fileWithPath + "< file.");
		return false;
	}

	//mmCIFFile.seekg(0, std::ios::end);
	//// reutrns "std::ios::pos_type" type (which seems to be int in VC++)
	//unsigned int fileSize = static_cast<unsigned int>(mmCIFFile.tellg());
	//mmCIFFile.seekg(0, std::ios::beg);	// Return to start
	//
	//char* pRawData = new char[fileSize];
	//
	//mmCIFFile.read(pRawData, fileSize);
	//mmCIFFile.close();


	// Tokenize to line
	const int BUFFER_SIZE = 16 * 1024;	// 16K per line seems like enough
	char* pLineBuffer = new char[BUFFER_SIZE];
	memset(pLineBuffer, 0, BUFFER_SIZE);

	while (mmCIFFile.getline(pLineBuffer, BUFFER_SIZE))
	{
		std::string curLine(pLineBuffer);
		this->m_vecEntireFileLines.push_back(std::string(curLine));

		// Tokenize with quoted strings

		std::vector<sToken> vecTokensCurLine;
		std::istringstream issCurLine(curLine);
		sToken curToken;

		while (issCurLine >> std::quoted(curToken.strValue)) 
		{
			curToken.processStringType();
			vecTokensCurLine.push_back(curToken);
		}

		this->m_vecEntireFileLinesTokens.push_back(vecTokensCurLine);

		memset(pLineBuffer, 0, BUFFER_SIZE);
	}

	// At this point the raw file is split into lines.
	// m_vecEntireFileLines is just the raw text (including quoted strings)
	// m_vecEntireFileLinesTokens is the tokenized version of this

	// First line is the data block header
	this->m_DataBlockHeader = this->m_vecEntireFileLines[0];

	// Parse the tokenized lines into categories
	// Categories start with a "#"
	// The next line is:
	// - the category
	// - the word "loop_" where the next line is the start of the categories
	// Category names start with "_"

	sCategory curCategory;
	for ( size_t lineIndex = 1; lineIndex < this->m_vecEntireFileLinesTokens.size(); lineIndex++ )
	{

		// New category? (i.e. is it a "#" symbol?)
		if (this->m_vecEntireFileLinesTokens[lineIndex][0].strValue == "#")
		{
			// Yes. Is this the first category?
			if (lineIndex > 1)
			{
				// No, so save the current one...
//				this->m_mapCatagories[curCategory.name] = curCategory;
				this->m_vecCategories.push_back(curCategory);

				// ...and clear for the new data
				curCategory.name = "";
				curCategory.bIsLoop = false;
				curCategory.vecColumnNames.clear();
				curCategory.vecData.clear();
				curCategory.vecFileLines.clear();
				curCategory.vecLinesAsTokens.clear();
			}

			// Add the "#" to the raw line text
			curCategory.vecFileLines.push_back(this->m_vecEntireFileLines[lineIndex]);

			// Is it the last entry (file ends with a single "#"
			if (lineIndex == (this->m_vecEntireFileLinesTokens.size() - 1))
			{
				// Yes, so save and exit this loop
				curCategory.vecFileLines.push_back(this->m_vecEntireFileLines[lineIndex]);
				this->m_vecCategories.push_back(curCategory);
				break;
			}

			// Is next line "loop_"?
			lineIndex++;
			if (this->m_vecEntireFileLinesTokens[lineIndex][0].strValue == "loop_")
			{
				// Yup. Add this, too
				curCategory.vecFileLines.push_back(this->m_vecEntireFileLines[lineIndex]);
				curCategory.bIsLoop = true;

				// move to next line
				lineIndex++;
			}// Is next line "loop_"?

			// Save all these values until the next "#"
			curCategory.vecFileLines.push_back(this->m_vecEntireFileLines[lineIndex]);
			curCategory.vecLinesAsTokens.push_back(this->m_vecEntireFileLinesTokens[lineIndex]);

		}
		else
		{
			// It's just a data line from this category
			curCategory.vecFileLines.push_back(this->m_vecEntireFileLines[lineIndex]);
			curCategory.vecLinesAsTokens.push_back(this->m_vecEntireFileLinesTokens[lineIndex]);

		}// New category?

	}//for ( size_t lineIndex...

	// Now go through the unordered categories and parse out the "loop_" items into columns
	for (sCategory& curCategory : this->m_vecCategories)
	{

		if (curCategory.bIsLoop)
		{
			// The category name starts with "_" and ends wit a "."
			// e.g.: 
			//	#
			//	loop_						
			//	_entity_poly_seq.entity_id	<-- the columns
			//	_entity_poly_seq.hetero		   (name of category is "_entity_poly_seq")
			//	_entity_poly_seq.mon_id
			//	_entity_poly_seq.num		<-- there are 4 columns
			//	1 n MET 1
			//	1 n GLU 2
			//	1 n HIS 3
			//	1 n SER 4


			// Name is 3rd location in index
			size_t dotIndex = curCategory.vecFileLines[2].find(".");
			curCategory.name = curCategory.vecFileLines[2].substr(0, dotIndex);


			curCategory.numColumns = 0;

			for (std::string curLine : curCategory.vecFileLines)
			{
				if (curLine == "#" || curLine == "loop_")
				{
					// Skip
					continue;
				}
				// Starts with "_"?
				if (curLine.substr(0, 1) == "_")
				{
					// Yup
					curCategory.numColumns++;
				}

			}//for (std::string curLine

			// Now parse out the columns and data

			// First the column names...
			for (size_t columnIndex = 0; columnIndex < curCategory.numColumns; columnIndex++)
			{
				sToken curToken = curCategory.vecLinesAsTokens[columnIndex][0];
				curCategory.vecColumnNames.push_back(curToken.strValue);
			}
			// Then the data
			// Starts right after the column names
			for (size_t dataRowIndex = curCategory.numColumns; dataRowIndex < curCategory.vecLinesAsTokens.size(); dataRowIndex++)
			{
				curCategory.vecData.push_back(curCategory.vecLinesAsTokens[dataRowIndex]);
			}//for (size_t dataRowIndex

		}
		else
		{
			// ISN'T a "loop_"
			// Name is 2nd entry:
			//	#
			//	_citation.book_publisher ?			<--- "_citation" is name
			//	_citation.country        UK
			//	_citation.id             primary

			size_t dotIndex = curCategory.vecFileLines[1].find(".");
			curCategory.name = curCategory.vecFileLines[1].substr(0, dotIndex);

		}//if (curCategory.bIsLoop)

	}//for (sCategory& curCategory 

	// Now generate an map index from the category vector
	for (sCategory& curCategory : this->m_vecCategories)
	{
		this->m_map_Name_to_Catagories[curCategory.name] = curCategory;

	}//for (sCategory& curCategory

	if (!this->m_LoadChemCompounds())
	{
		this->m_vecErrors.push_back("Couldn't find any chemical compounds.");
	}

	this->m_ScanAminoAcidsFromAtomList();

	this->m_AddHydrogensToAminoAcids();

	// Calculate average position of each amino acid
	for (sAminoAcid& curAA : this->m_vecAminoAcids)
	{
		// Force recalculation
		curAA.getAveragedLocation(true);
	}

	return true;
}


bool cCIFLoader::m_LoadChemCompounds(void)
{
	std::map<std::string, sCategory>::iterator itCC = this->m_map_Name_to_Catagories.find("_chem_comp");
	if (itCC == this->m_map_Name_to_Catagories.end())
	{
		return false;
	}

	this->m_vecChemCompounds.clear();

	for (std::vector<std::vector<sToken>>::iterator itCurCC = itCC->second.vecData.begin(); itCurCC != itCC->second.vecData.end(); itCurCC++)
	{
		sChemCompound curCC;
		curCC.formula = itCurCC->at(0).strValue;	// "C3 H7 N O2"
		curCC.weight = itCurCC->at(1).dValue;		// 89.093
		curCC.id = itCurCC->at(2).strValue;			// ALA
		curCC.name = itCurCC->at(4).strValue;		// ALANINE
		curCC.type = itCurCC->at(6).strValue;		// "L-PEPTIDE LINKING"
		this->m_ParseChemCompFormula(curCC.formula, curCC.mapAtomCount);
		this->m_vecChemCompounds.push_back(curCC);
	}

	return true;
}




// This gets information about the protien:
size_t cCIFLoader::getChemCompoundList(std::vector<sChemCompound>& vecChemCompounds)
{
	vecChemCompounds.clear();
	for (sChemCompound curCC : this->m_vecChemCompounds)
	{
		vecChemCompounds.push_back(curCC);
	}
	return vecChemCompounds.size();
}

// e.g. returns "ALANINE" from "ALA" (returns empty string if not found)
std::string cCIFLoader::getChemCompoundNameFromID(std::string idToFind)
{
	for (sChemCompound curCC : this->m_vecChemCompounds)
	{
		if (curCC.id == idToFind)
		{
			return curCC.name;
		}
	}
	// Didn't find a match
	return "";
}


// Gets information of all the atoms in the molecule
// (returns number of atoms found or zero (0) for none
size_t cCIFLoader::getAtomList(std::vector<sAtom>& vecAtoms)
{
	vecAtoms.clear();
	for (sAtom curAtom : this->m_vecAtoms)
	{
		vecAtoms.push_back(curAtom);
	}
	return vecAtoms.size();
}


// Gets information of all the amino acids in molecule
// (returns number found or zero (0) for none)
size_t cCIFLoader::getAminoAcidList(std::vector<sAminoAcid>& vecAminoAcids)
{
	vecAminoAcids.clear();
	for (sAminoAcid curAA : this->m_vecAminoAcids)
	{
		vecAminoAcids.push_back(curAA);
	}
	return vecAminoAcids.size();
}



bool cCIFLoader::m_ScanAminoAcidsFromAtomList(void)
{
	// std::vector<sAtom> m_vecAtoms;
	// std::vector<sAminoAcid> m_vecAminoAcids;

	std::map<std::string, sCategory>::iterator itAS = this->m_map_Name_to_Catagories.find("_atom_site");
	if (itAS == this->m_map_Name_to_Catagories.end())
	{
		return false;
	}

//	this->m_vecChemCompounds.clear();

	std::vector<std::vector<sToken>>::iterator itCurAtom = itAS->second.vecData.begin();

	int currentAAIndex = 1;
	sAminoAcid curAA;
	curAA.id = itCurAtom->at(5).strValue;		// _atom_site.label_comp_id 
	curAA.sequenceID = itCurAtom->at(8).iValue;	// _atom_site.label_seq_id

	for (; itCurAtom != itAS->second.vecData.end(); itCurAtom++)
	{

		int curSequenceID = itCurAtom->at(8).iValue;	// _atom_site.label_seq_id
		// Is this a new amino acid? 
		// (is the ID different from the current one)
		if (curSequenceID != curAA.sequenceID)
		{
			// Yup, it's new
			this->m_vecAminoAcids.push_back(curAA);
			// Clear for new AA
			curAA.id = itCurAtom->at(5).strValue;		// _atom_site.label_comp_id 
			curAA.sequenceID = itCurAtom->at(8).iValue;	// _atom_site.label_seq_id
			curAA.vecAtoms.clear();
			curAA.vecConnectedAminoAcidIndexes.clear();
		}


		sAtom curAtom;
		curAtom.symbol = itCurAtom->at(2).strValue;
		curAtom.id = itCurAtom->at(1).iValue;
		curAtom.positionXYZ.x = itCurAtom->at(10).dValue;
		curAtom.positionXYZ.y = itCurAtom->at(11).dValue;
		curAtom.positionXYZ.z = itCurAtom->at(12).dValue;
		// Add atom
		this->m_vecAtoms.push_back(curAtom);
		// Add atom to Amino Acid
		curAA.vecAtoms.push_back(curAtom);

	}// for (; itCurAtom !


	// the amino acids are connected in a linear chain (in this case)
	// 1st and last ones aren't connected to anything
	for (size_t AAindex = 0; AAindex != this->m_vecAminoAcids.size(); AAindex++)
	{
		// 1st one?
		if (AAindex == 0)
		{
			// Yup. Only one connection, then
			this->m_vecAminoAcids[AAindex].vecConnectedAminoAcidIndexes.push_back(this->m_vecAminoAcids[AAindex + 1].sequenceID);
		}
		// Last one?
		else if ( AAindex == (this->m_vecAminoAcids.size() - 1) )
		{ 
			// Yup. Only connected to prior AA	
			this->m_vecAminoAcids[AAindex].vecConnectedAminoAcidIndexes.push_back(this->m_vecAminoAcids[AAindex - 1].sequenceID);
		}
		else
		{
			// Connected to prior and next 
			this->m_vecAminoAcids[AAindex].vecConnectedAminoAcidIndexes.push_back(this->m_vecAminoAcids[AAindex - 1].sequenceID);
			this->m_vecAminoAcids[AAindex].vecConnectedAminoAcidIndexes.push_back(this->m_vecAminoAcids[AAindex + 1].sequenceID);
		}
	}//for (size_t AAindex = 0


	return true;
}

// e.g. returns "ALA" from "ALANINE" (returns empty string if not found)
std::string cCIFLoader::getChemCompoundIDFromName(std::string nameToFind)
{
	for (sChemCompound curCC : this->m_vecChemCompounds)
	{
		if (curCC.name == nameToFind)
		{
			return curCC.id;
		}
	}
	// Didn't find a match
	return "";
}

bool cCIFLoader::m_AddHydrogensToAminoAcids(void)
{
	if (this->m_vecChemCompounds.empty())
	{
		if (!this->m_LoadChemCompounds())
		{
			this->m_vecErrors.push_back("Can't add hydrogens to amino acids because checmical compounds can't be loaded.");
			return false;
		}
	}
	// Find the list of chemical compounds ("_chem_comp")
	std::map<std::string, sCategory>::iterator itCC = this->m_map_Name_to_Catagories.find("_chem_comp");
	if (itCC == this->m_map_Name_to_Catagories.end())
	{
		return false;
	}

	// Formula stored like this: "C3 H7 N O2"
	// When bound to another amino acid, a water (H2O) is (usually) 
	//  released, so there is 1 fewer oxygen and 2 fewer hydrogens
	// Location of hydrogens isn't stored in crystal structure

	for ( sAminoAcid& curAA : this->m_vecAminoAcids)
	{
		sChemCompound foundCompound;
		if (this->m_FindChemCompound(curAA.id, foundCompound))
		{
			int numHydrogens = foundCompound.mapAtomCount["H"];
			numHydrogens -= 2;
			if (numHydrogens > 0)
			{
				class cAtomEqualPF
				{
				public:
					std::string symbol;
					cAtomEqualPF(std::string atomSymbolToFind)
					{
						this->symbol = atomSymbolToFind;
					}
					bool operator()(sAtom testAtom)
					{
						if (testAtom.symbol == symbol)
						{
							return true;
						}
						return false;
					}
				};

				int numHydrogensPresent = (int)std::count_if(curAA.vecAtoms.begin(), curAA.vecAtoms.end(), cAtomEqualPF("H"));
				// Add remaining hydrogens
				int hydrogensToAdd = numHydrogens - numHydrogensPresent;
				if (hydrogensToAdd > 0)
				{
					for (int count = 0; count < hydrogensToAdd; count++)
					{
						sAtom newH;
						newH.id = -1;	// Not tracked
						newH.symbol = "H";
						curAA.vecAtoms.push_back(newH);
					}
				}//if (hydrogensToAdd > 0)

			}//if (numHydrogens > 0)
		}//for ( sAminoAcid& curAA
		
	}//for ( sAminoAcid& curAA


	return true;
}

bool cCIFLoader::m_FindChemCompound(std::string strCompoundID, sChemCompound& foundCompound)
{
	for (sChemCompound curCC : this->m_vecChemCompounds)
	{
		if (curCC.id == strCompoundID)
		{
			//Found it
			foundCompound = curCC;
			return true;
		}
	}
	return false;
}


// Parses the _chem_comp formula, retuning number of atoms
// "C6 H15 N4 O2" is for ARGININE, for example
// Map would contain {"C",6"}{"H",15}{"N",4}{"O",2}
bool cCIFLoader::m_ParseChemCompFormula(std::string theFormula, std::map<std::string /*atom*/, unsigned int /*count*/>& mapAtomCount)
{
	std::stringstream ssFormula;
	ssFormula << theFormula;
	// Tokenize
	std::vector<std::string> vecAtoms;
	std::string curToken;
	while (ssFormula >> curToken)
	{
		vecAtoms.push_back(curToken);
	}

	// https://cif-dictionaries.iucr.org/cifdic/dichtm.php?dic=mmcif_pdbx&show=_chem_comp.formula
	// Ordering is "C" then "H", then alphabetic
	// If no carbon, then atoms are alphabetic

	for (std::string atomAndNumber : vecAtoms)
	{
		// Scan to first number character
		size_t charIndex = 0;
		for (; charIndex != atomAndNumber.size(); charIndex++)
		{
			char curChar = atomAndNumber[charIndex];
			if (isdigit(curChar))
			{
				// Found a number
				break;
			}
		}

		// Did we find a number? (is charIndex inside the string?)
		if (charIndex >= atomAndNumber.size())
		{
			// No, so it's just the atom symbol
			// Which means it just one atom
			mapAtomCount[atomAndNumber] = 1;
		}
		else
		{
			// It's an atom AND a number
			std::string atomSymbol = atomAndNumber.substr(0, charIndex);
			std::string numAtoms = atomAndNumber.substr(charIndex, atomAndNumber.size());

			mapAtomCount[atomSymbol] = atoi(numAtoms.c_str());
		}
	}//for (std::string atomAndNumber : vecAtoms)

	return true;
}


std::string cCIFLoader::getDataBlockHeader(bool bStrip_data_prefix /*=true*/)
{
	std::string dataBlockHeader = this->m_DataBlockHeader;

	if (bStrip_data_prefix)
	{
		// Starts with "data_"? 
		const size_t DATA_STRING_LENGTH = std::string("data_").length();

		if (this->m_DataBlockHeader.substr(0, DATA_STRING_LENGTH) == "data_")
		{
			dataBlockHeader = this->m_DataBlockHeader.substr(5, this->m_DataBlockHeader.length() - DATA_STRING_LENGTH);
		}
	}

	return dataBlockHeader;
}


std::string cCIFLoader::getLastError(bool bAndClear /*=true*/)
{
	std::stringstream ssError;
	for (std::string error : this->m_vecErrors)
	{
		ssError << error;
	}
	if (bAndClear)
	{
		this->m_vecErrors.clear();
	}
	return ssError.str();
}

void cCIFLoader::setBasePath(std::string basePathWithNoSlash)
{
	this->m_BasePathWithSlash = basePathWithNoSlash + '/';
	return;
}

std::string cCIFLoader::getBasePathWithSlash(void)
{
	return this->m_BasePathWithSlash;
}
