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












	return 0;
}
