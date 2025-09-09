//////////////////////////////////////////////////////////////////////////////////////////////
//version: 0.2		// all links woring except /AUTOSAR
//////////////////////////////////////////////////////////////////////////////////////////////

#include <string.h>
#include <stdio.h>
#include <libxml/parser.h>
#include <libxml/xpath.h>

xmlDocPtr getdoc (char *docname);							// parse file
char * getpath(xmlNodePtr cur);
char * bindstrs(char str1[], char str2[]);
xmlNodePtr gotoentry(xmlDocPtr doc, xmlChar * entry_keyword);
xmlNodePtr getelement(xmlNodePtr root, char name[]);
xmlNodePtr stepARPACKAGE(xmlNodePtr cur, char shortname[]);				// step down a "AR-PACKAGES"-element and a "AR-PACKAGE"-element in the arxml-file
xmlNodePtr stepELEMENTS(xmlNodePtr cur);  // step down a "ELEMENTS"-element
xmlNodePtr stepDEST(xmlNodePtr cur, char destination[], char shortname[]);  // step down the given <DEST>-element in the arxml-file
xmlNodePtr folref(xmlNodePtr root, char destination[], char reference[]);		// navigate to a reference given in the arxml-file
xmlNodePtr seekSN(xmlNodePtr cur, xmlNodePtr tmp, char shortname[]);  // seek SHORT-NAME down in DOM // rekursiv //cur:=start, tmp=0 (it has to be zero!!), SN:=what are you looking for

xmlDocPtr getdoc (char *docname)
{
  xmlDocPtr doc;
  doc = xmlParseFile(docname);
  return doc;
}

xmlNodePtr stepARPACKAGE(xmlNodePtr cur, char shortname[])
{
xmlNodePtr tmp;
xmlNodePtr tmp1;

for(; cur; cur=cur->next) {
//	printf("\ttype: %i, name: %s\n",cur->type, cur->name);
	if( (cur->type == XML_ELEMENT_NODE) & (strcmp(cur->name,"AR-PACKAGES") == 0) ) {
		for(tmp=cur->children; tmp; tmp=tmp->next) {
//			printf("\t\ttype: %i, name: %s\n",tmp->type, tmp->name);
			if( (cur->type == XML_ELEMENT_NODE) & (strcmp(tmp->name,"AR-PACKAGE") == 0) ) {
				for(tmp1=tmp->children; tmp1; tmp1=tmp1->next) {
//					printf("\t\t\ttype: %i, name: %s\n",tmp1->type, tmp1->name);
					if( (cur->type == XML_ELEMENT_NODE) & (strcmp(tmp1->name,"SHORT-NAME") == 0) ) {
//						printf("\t\t\t\tSN: %s\n",tmp1->children->content);
						if( strcmp(tmp1->children->content,shortname) == 0 ) {
//							printf("func(): %s\n", tmp1->children->content);
							return tmp1;
						}
					}
				}
			}
		}
	}
}
return 0;
}

xmlNodePtr stepELEMENTS(xmlNodePtr cur)
{
xmlNodePtr tmp;
for(; cur; cur=cur->next) {
//  printf("\t\ttype: %i, name: %s\n",cur->type, cur->name);
  if( (cur->type == XML_ELEMENT_NODE) & (strcmp(cur->name,"ELEMENTS") == 0) ) {
//    return cur->children;
    return cur;
  }
}
return 0;
}

xmlNodePtr stepDEST(xmlNodePtr cur, char destination[], char shortname[])
{
xmlNodePtr tmp;
xmlNodePtr tmp1;
for(tmp=cur->children; tmp; tmp=tmp->next) {
//      printf("\t\t\ttype: %i, name: %s\n",tmp->type, tmp->name);
      if( (cur->type == XML_ELEMENT_NODE) & (strcmp(tmp->name,destination) == 0) ) {
        for(tmp1=tmp->children; tmp1; tmp1=tmp1->next) {
//          printf("\t\t\t\ttype: %i, name: %s\n",tmp1->type, tmp1->name);
          if( (cur->type == XML_ELEMENT_NODE) & (strcmp(tmp1->name,"SHORT-NAME") == 0) ) {
//            printf("\t\t\t\t\tSN: %s\n",tmp1->children->content);
            if( strcmp(tmp1->children->content,shortname) == 0 ) {
//              printf("%s\n", tmp1->children->content);
              return tmp1->parent;
            }
          }
        }
      }
    }
return 0;
}

xmlNodePtr folref(xmlNodePtr root, char destination[], char reference[])
{
  xmlNodePtr dest=root->children;
  xmlNodePtr deback;
  char *str = (char *)malloc(sizeof(char)*(strlen(reference)+1));
  strcpy(str, reference);   // because reference is (const char*) and we need to modifi the string in strtok()
  char *token = strtok(str, "/");
  char *tok;

  while ( (token != NULL) && ( dest ) ) {
    tok = token;
    token = strtok(NULL, "/");
    if(token != NULL) {
      dest=stepARPACKAGE(dest, tok);
      if( dest == NULL ) { break; } //check for bad ref and exit
      deback = dest;
//      printf("str:  %p,\t%s\n",  dest, tok);
    }
  }
  if( dest ) {  // handle good link -> ELEMENTS -> DEST
    dest=stepELEMENTS(dest);
//    printf("last: %s\n", tok);
    deback=stepDEST(dest, destination, tok);
    free(str);
    return deback;
  }
  // handle bullshit links-----------------------------------------------
  deback=stepELEMENTS(deback);

  while(token != NULL) {
//    printf("str:  %s\n", tok);
    deback=seekSN(deback, 0, tok);
    tok = token;
    token = strtok(NULL, "/");
  }
//    printf("str:  %s\n", tok);
  deback=seekSN(deback, 0, tok);

  free(str);
  return deback->parent;
}

xmlNodePtr seekSN(xmlNodePtr cur, xmlNodePtr tmp, char shortname[])
{
  while (cur && (tmp == NULL) ) {
    if (cur->type == XML_ELEMENT_NODE) {
      if( (strcmp(cur->name,"SHORT-NAME") == 0) ) {
//        printf("tmp: %p, name: %s, %s\n", tmp, cur->name, cur->children->content);
        if( strcmp(cur->children->content,shortname) == 0 ) {
          tmp=cur;
        }
      }
      tmp=seekSN(cur->children, tmp, shortname);
    }
  cur=cur->next; }
//return tmp;
return tmp;
}

char * getpath(xmlNodePtr cur)
{
  char * path = ""; // it has to be initialized like that
  xmlNodePtr tmp;

  while(cur)
  {
    if(cur->type == XML_ELEMENT_NODE) {
//    printf("\ttype: %i, name: %s\n",cur->type, cur->name);
      tmp=getelement(cur, "SHORT-NAME");
      if(tmp) {
        path=bindstrs(tmp->children->content, path);
        path=bindstrs("/", path);
      }
    }
    cur=cur->parent;
  }
  return path;
}

char * bindstrs(char str1[], char str2[])
{
char * str;

  if((str = malloc(strlen(str1)+strlen(str2)+1)) != NULL){
    str[0] = '\0';   // ensures the memory is an empty string
    strcat(str,str1);
    strcat(str,str2);
    return str;
  } else {
    fprintf(stderr,"malloc failed!\n");
    return 0;
  }
}

xmlNodePtr getelement(xmlNodePtr root, char name[]) // get child node from current level, if the string cloud no be $
{
	xmlNodePtr cur;

	cur=root->children;
	while( (cur) && (strcmp(cur->name,name) != 0) ) {
		cur=cur->next;
	}
	return cur;
}

xmlNodePtr gotoentry(xmlDocPtr doc, xmlChar * entry_keyword)
{
  xmlXPathContextPtr context;
  xmlXPathObjectPtr result;
  xmlNodePtr start;

  //start a xpath seek to get the entry node
  context = xmlXPathNewContext(doc);
  if (context == NULL) { printf("Error in xmlXPathNewContext\n"); return NULL; }
  xmlXPathRegisterNs(context,  BAD_CAST "AR", BAD_CAST "http://autosar.org/schema/r4.0");   // set default namspace to "AR" according to AUT$
  result = xmlXPathEvalExpression(entry_keyword, context);
  if (result == NULL) { printf("Error in xmlXPathEvalExpression\n"); return NULL; }
  if (xmlXPathNodeSetIsEmpty(result->nodesetval)) { xmlXPathFreeObject(result); printf("No entry result\n"); return NULL; }
  if (result->nodesetval->nodeNr != 1) { printf("There are more than 1 result. But only 1 is allowed.\n"); return NULL; }

  start=result->nodesetval->nodeTab[0];
  //free the used space
  xmlXPathFreeContext(context);
  xmlXPathFreeObject(result);

  return start;
}
