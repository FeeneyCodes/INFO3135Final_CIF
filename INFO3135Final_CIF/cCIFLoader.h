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

class cCIFLoader
{
public:
	bool Load_CIF_File(std::string fileName);

	void setBasePath(std::string basePathWithNoSlash);
	std::string getBasePathWithSlash(void);

	std::string getDataBlockHeader(bool bStrip_data_prefix = true);

	std::string getLastError(bool bAndClear = true);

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
		std::vector<std::string> vecColumnNames;
		std::vector<sToken> vecData;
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
	          /*details*/  sCategory > m_mapCatagories;

	std::vector<std::string> m_vecErrors;
};