#include "cCIFLoader.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdlib.h>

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
			if (lineIndex == this->m_vecEntireFileLinesTokens.size())
			{
				// Yes, so save and exit this loop
				curCategory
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
