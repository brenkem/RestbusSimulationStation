// related to the release 4.1 of the AUTOSAR Standard

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libxml/parser.h>
#include <libxml/xpath.h>
#include "libautosar.h"

xmlNodePtr printxml(FILE *file, xmlNodePtr cur, const char tag[], int j)
{
	int i;
	if(cur) {
		for(i=0; i<j; i++) { fprintf(file, "\t"); }
		fprintf(file, "<%s>%s</%s>\n", tag, cur->children->content, tag);
	}
	return cur;		// 0..if cur unvalid
}

int main(int argc, char **argv)
{
	int i;
	char buff[6];
	xmlDocPtr doc = NULL;
	xmlNodePtr rootar, root, cur, clust, condi, phych, fratr, curfr, canfr, pdtfr, pduty, sitpd, isign, licon, racoe, syssi, istip, comet, comsc, ptime, pdunm, syssg;
  xmlChar *	chsig;
  xmlChar *	chcat;
	xmlChar * entry_keyword = (xmlChar*) "//AR:CAN-CLUSTER";
	xmlAttrPtr attr;
	xmlChar *	atmp;

	if (argc != 3) { fprintf(stderr, "Error: wrong number of arguments. Usage: %s <input>.arxml <output>.xml\n", argv[0]); return 1; }

	FILE *file = fopen(argv[2], "w");
	if (file == NULL) { printf("Error opening file!\n"); return 1; }
	fprintf(file, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");	// write header to file
	fprintf(file, "<CONFIGURATION>\n");	// write header to file

	doc = xmlParseFile(argv[1]);
	if (doc == NULL ) printf("Document parsing failed. \n");
	rootar = xmlDocGetRootElement(doc);	 //Gets the root element of the XML Doc
	if (rootar == NULL) { xmlFreeDoc(doc); printf("Document error!\n"); }

	// look for entry node
	root=gotoentry(doc, entry_keyword);	// set the found CAN-CLUSTER
	if (root == NULL) { printf("Entry error\n"); return 1; }

	// start to extract the needed infos from file

//	clust=getelement(root, "SHORT-NAME");
//	printf("FRAME: %s\n", clust->children->content);
		cur=getelement(root, "CAN-CLUSTER-VARIANTS");
			condi=getelement(cur, "CAN-CLUSTER-CONDITIONAL");
//				cur=getelement(condi, "BAUDRATE");
//				printf("BAUD:  %s\n", cur->children->content);
//				cur=getelement(condi, "CAN-FD-BAUDRATE");
//				printf("BAUD-FD: %s\n\n", cur->children->content);
				cur=getelement(condi, "PHYSICAL-CHANNELS");
				phych=getelement(cur, "CAN-PHYSICAL-CHANNEL");
						cur=getelement(phych, "FRAME-TRIGGERINGS");
							fratr=getelement(cur, "CAN-FRAME-TRIGGERING");// enter CAN-FRAME-TRIGGERING
							while (fratr) {
								if(fratr->type == XML_ELEMENT_NODE) {
								fprintf(file, "<FRAME>\n");
									cur=getelement(fratr, "FRAME-PORT-REFS");
										cur=getelement(cur, "FRAME-PORT-REF");
										attr=cur->properties;
										cur=folref(rootar, xmlGetProp(cur, attr->name), cur->children->content);
											cur=getelement(cur, "COMMUNICATION-DIRECTION");
											printxml(file, cur, cur->name, 1);
									curfr=getelement(fratr, "FRAME-REF");
									attr=curfr->properties;
										canfr=folref(rootar, xmlGetProp(curfr, attr->name), curfr->children->content);
											cur=getelement(canfr, "SHORT-NAME");
											printxml(file, cur, cur->name, 1);
											cur=getelement(canfr, "FRAME-LENGTH");
											printxml(file, cur, cur->name, 1);
											fprintf(file, "\t<PDU>\n");
											cur=getelement(canfr, "PDU-TO-FRAME-MAPPINGS");
											pdtfr=getelement(cur, "PDU-TO-FRAME-MAPPING");
												cur=getelement(pdtfr, "SHORT-NAME");
												printxml(file, cur, cur->name, 2);
												cur=getelement(pdtfr, "PACKING-BYTE-ORDER");
												printxml(file, cur, cur->name, 2);
												cur=getelement(pdtfr, "START-POSITION");
												printxml(file, cur, cur->name, 2);
												cur=getelement(pdtfr, "PDU-REF");
												attr=cur->properties;
												atmp =xmlGetProp(cur, attr->name);
												chsig=atmp;
													pduty=folref(rootar, atmp, cur->children->content);
													cur=getelement(pduty, "LENGTH");
													printxml(file, cur, cur->name, 2);
											fprintf(file, "\t</PDU>\n");
									curfr=getelement(fratr, "CAN-ADDRESSING-MODE");
									printxml(file, curfr, curfr->name, 1);
									curfr=getelement(fratr, "CAN-FD-FRAME-SUPPORT");
									printxml(file, curfr, curfr->name, 1);
									curfr=getelement(fratr, "IDENTIFIER");
									printxml(file, curfr, curfr->name, 1);

//												cur=getelement(pdtfr, "PDU-REF");
//												attr=cur->properties;
//												atmp =xmlGetProp(cur, attr->name);
//												chsig=atmp;
//													pduty=folref(rootar, atmp, cur->children->content);

													////////// check PDU type //////////
													if( strcmp(chsig,"I-SIGNAL-I-PDU") == 0 ) {
													// get time settings
													cur=getelement(pduty, "I-PDU-TIMING-SPECIFICATIONS");
														cur=getelement(cur, "I-PDU-TIMING");
															//cur=getelement(cur, "MINIMUM-DELAY");
														cur=getelement(cur, "TRANSMISSION-MODE-DECLARATION");
															cur=getelement(cur, "TRANSMISSION-MODE-TRUE-TIMING");
																ptime=getelement(cur, "CYCLIC-TIMING");
																		cur=getelement(ptime, "TIME-OFFSET");
																				if(cur) {
																				cur=getelement(cur, "VALUE");
																				printxml(file, cur, cur->parent->name, 1);}
																		cur=getelement(ptime, "TIME-PERIOD");
																			cur=getelement(cur, "VALUE");
																			printxml(file, cur, cur->parent->name, 1);
														cur=getelement(pduty, "I-SIGNAL-TO-PDU-MAPPINGS");
															istip=getelement(cur, "I-SIGNAL-TO-I-PDU-MAPPING");


					while(istip) {
						if(istip->type == XML_ELEMENT_NODE) {

							cur=getelement(istip, "I-SIGNAL-REF");
							if (cur) {		// because there is a "I-SIGNAL-GROUP-REF" in "I-SIGNAL-REF"
							fprintf(file, "\t<SIGNAL>\n");
							attr=cur->properties;
								isign=folref(rootar, xmlGetProp(cur, attr->name), cur->children->content);
								cur=getelement(istip, "SHORT-NAME");
								printxml(file, cur, cur->name, 2);
								cur=getelement(isign, "DESC");
									cur=getelement(cur, "L-2");
									printxml(file, cur, cur->parent->name, 2);
								cur=getelement(isign, "LENGTH");
								printxml(file, cur, cur->name, 2);
								cur=getelement(isign, "NETWORK-REPRESENTATION-PROPS");
									cur=getelement(cur, "SW-DATA-DEF-PROPS-VARIANTS");
										cur=getelement(cur, "SW-DATA-DEF-PROPS-CONDITIONAL");
												cur=getelement(cur, "COMPU-METHOD-REF");						//	COMPU-METHOD-REF
												attr=cur->properties;
													comet=folref(rootar, xmlGetProp(cur, attr->name), cur->children->content);
													cur=getelement(comet, "CATEGORY");
														printxml(file, cur, cur->name, 2);
													chcat=cur->children->content;
													if ( strcmp(chcat,"LINEAR") == 0 ) {
													fprintf(file, "\t\t<COMPU-SCALE>\n");	// gain signal values
													cur=getelement(comet, "UNIT-REF");
													if(cur) {
														attr=cur->properties;
															cur=folref(rootar, xmlGetProp(cur, attr->name), cur->children->content);
															cur=getelement(cur, "DISPLAY-NAME");
																printxml(file, cur, cur->name, 3);
														}
													cur=getelement(comet, "COMPU-INTERNAL-TO-PHYS");
														cur=getelement(cur, "COMPU-SCALES");
															cur=getelement(cur, "COMPU-SCALE");
																cur=getelement(cur, "LOWER-LIMIT");
																printxml(file, cur, cur->name, 3);
																cur=getelement(cur->parent, "UPPER-LIMIT");
																printxml(file, cur, cur->name, 3);


																racoe=getelement(cur->parent, "COMPU-RATIONAL-COEFFS");
																	cur=getelement(racoe, "COMPU-NUMERATOR");
																		licon=getelement(cur, "V");
																		i=0;	// get polynom list of NUMERATOR
																		while(licon) {
																			if(licon->type == XML_ELEMENT_NODE) {
																				sprintf(buff, "%s%i", "NP", i);
																				printxml(file, licon, buff, 3);
//																				printf("%s: %s\n", buff, licon->children->content);
																				i++;
																			}
																		licon=licon->next; }

																	cur=getelement(racoe, "COMPU-DENOMINATOR");
																		licon=getelement(cur, "V");
																		i=0;
																		while(licon) {	// get polynomlist of DENOMINATOR
																			if(licon->type == XML_ELEMENT_NODE) {
																				cur=getelement(licon, "V");
																				sprintf(buff, "%s%i", "DP", i);
																				printxml(file, licon, buff, 3);
//																				printf("%s: %s\n", buff, licon->children->content);
																				i++;
																			}
																		licon=licon->next; }

													fprintf(file, "\t\t</COMPU-SCALE>\n");
													}
													else if( strcmp(chcat,"TEXTTABLE") == 0 ) {
													cur=getelement(comet, "COMPU-INTERNAL-TO-PHYS");
														cur=getelement(cur, "COMPU-SCALES");
															comsc=getelement(cur, "COMPU-SCALE");
															while(comsc) {	// get all TEXTTABLE COMPU-SCALE's
															if(comsc->type == XML_ELEMENT_NODE) {			// TEXTTABLE: LOWER-LIMIT == UPPER-LIMIT ??? (seems to be...but ever?...maybe make if later)
																fprintf(file, "\t\t<COMPU-SCALE>\n");
																cur=getelement(comsc, "LOWER-LIMIT");
																printxml(file, cur, "VALUE", 3);
																cur=getelement(comsc, "COMPU-CONST");
																cur=getelement(cur, "VT");
																printxml(file, cur, cur->name, 3);
																fprintf(file, "\t\t</COMPU-SCALE>\n");
															}
														comsc=comsc->next; }
													}
							cur=getelement(istip, "PACKING-BYTE-ORDER");
								printxml(file, cur, cur->name, 2);
							cur=getelement(istip, "START-POSITION");
								printxml(file, cur, cur->name, 2);
							fprintf(file, "\t</SIGNAL>\n");
							}
							else { break; }
						}
					istip=istip->next; }
													}

													else if ( strcmp(chsig,"NM-PDU") == 0 ) {
														fprintf(file, "\t<SIGNAL>\n");
															cur=getelement(pduty, "I-SIGNAL-TO-I-PDU-MAPPINGS");
																pdunm=getelement(cur, "I-SIGNAL-TO-I-PDU-MAPPING");
																	cur=getelement(pdunm, "SHORT-NAME");
																	printxml(file, cur, cur->name, 2);
																	syssg=getelement(pdunm, "I-SIGNAL-REF");
																	attr=syssg->properties;
																	canfr=folref(rootar, xmlGetProp(syssg, attr->name), syssg->children->content);
																		cur=getelement(canfr, "DESC");
																			cur=getelement(cur, "L-2");
																			printxml(file, cur, cur->parent->name, 2);
																		cur=getelement(canfr, "LENGTH");
																		printxml(file, cur, cur->name, 2);
																	cur=getelement(pdunm, "PACKING-BYTE-ORDER");
																	printxml(file, cur, cur->name, 2);
																	cur=getelement(pdunm, "START-POSITION");
																	printxml(file, cur, cur->name, 2);
																	cur=getelement(pdunm, "TRANSFER-PROPERTY");
																	printxml(file, cur, cur->name, 2);
														fprintf(file, "\t</SIGNAL>\n");
													}
/*
													else if ( strcmp(chsig,"DCM-I-PDU") == 0 ) {
														cur=getelement(pduty, "DIAG-PDU-TYPE");
                     			printf("  DIAGT: %s\n", cur->children->content);
													}
													else if ( strcmp(chsig,"N-PDU") == 0 ) {
														printf("Check N-PDU....nothing to do here.\n");
													}
													else {
														printf("The PUD-type %s is currently not supported.\n", atmp);
*/


									// PDU-TRIGGERINGS
							fprintf(file, "</FRAME>\n");
						}
					fratr=fratr->next; }
	fprintf(file, "</CONFIGURATION>\n");	// close file

	fclose(file);
	xmlFreeDoc(doc);
	xmlCleanupParser();
	return 0;
}
