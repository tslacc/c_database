#include "dbController.h"
#include "lib_consoleInput.h"
#include "lib_database.h"
#include "strTokenizer.h"
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static struct Relation *getRelationByNameFromDB(const struct Database *const db, const char *const name){
	for(unsigned int i = 0; i < db->relationsUsed; i++){
		if(strcmp(db->relations[i]->name, name)==0){
			return(db->relations[i]);
		}
	}
	return NULL;
}
static void dbCreateTableHandler(struct DBController *const dbc, const char *const cmd, const struct StringTokens *tok){
	if(tok->tokenCount!=3) return;
	printf("Making relation w args %p, %s, %s\n", dbc->currentDB, cmd+tok->tokens[1], cmd+tok->tokens[2]);
	printf("atoi %u\n", atoi(cmd+tok->tokens[2]));
	dbc->view->rel = dbMakeRelation(dbc->currentDB, cmd+tok->tokens[1], atoi(cmd+tok->tokens[2]));
	printf("Generated relation %p on line %u\n", dbc->view->rel, __LINE__);
}
static void viewSelectColumns(struct View *const view, const char *const cmd, const struct StringTokens *tok, const unsigned int begin, const unsigned int end){
	unsigned int *validCols = 0;
	unsigned int validColCount = 0;
	for(unsigned int i = begin; i < end; i++){
		for(unsigned int j = 0; j < view->rel->fieldsUsed; j++){
			if(strcmp(view->rel->fields[j], cmd+tok->tokens[i])==0){
				// Validate that there are no duplicates
				unsigned int duplicate = 0;
				for(unsigned int k = 0; k < validColCount; k++){
					if(validCols[k]==j){
						duplicate = 1;
						break;
					}
				}
				if(duplicate!=0) 
					break;
				validColCount++;
				validCols = realloc(validCols, sizeof(unsigned int)*validColCount);
				validCols[validColCount-1]=j;
				break;
			}
		}
	}
	view->numSelectedColumns = validColCount;
	view->selectedColumns = validCols;
}
// SELECT cols,... FROM relation and apply to DBController
static void dbSelectHandler(struct DBController *const dbc, const char *const cmd, const struct StringTokens *tok){
	if(tok->tokenCount<4) return;
	dbc->view->rel = getRelationByNameFromDB(dbc->view->db, cmd+tok->tokens[tok->tokenCount-1]);
	viewSelectColumns(dbc->view, cmd, tok, 1, tok->tokenCount-2);
}
static void dbDropHandler(struct DBController *const dbc, const char *const cmd, const struct StringTokens *const tok){
	if(tok->tokenCount<3) return;
	//What is being dropped?
	const char *const dropArg = cmd+tok->tokens[1];
	if(strcmp(dropArg,"TABLE")){
		if(dbc->view->db!=NULL && dbc->view->rel!=NULL){
			databaseDropRelation(dbc->view->db, dbc->view->rel);
		}
	} else if(strcmp(dropArg,"COLUMNS")){
	}
}
// INSERT name, col values
static void dbInsertHandler(struct DBController *const dbc, const char *const cmd, const struct StringTokens *const tok){
	if(tok -> tokenCount != 2+dbc->view->numSelectedColumns) return;
	relationMakeRecord(dbc->view->rel, cmd+tok->tokens[1]);
}
static void dbAlterHandler(struct DBController *const dbc, const char *const cmd, const struct StringTokens *const tok){
	if(tok->tokenCount!=3) return;
	if(strcmp(cmd+tok->tokens[1], "TABLE")==0)
		dbc->view->rel = getRelationByNameFromDB(dbc->view->db, cmd+tok->tokens[2]);
}
/*static void dbPrintHandler(struct DBController *dbc)
Print the view's selected columns and rows.
*/
static void dbNameColumns(struct DBController *const dbc, const char *const cmd, const struct StringTokens *const tok){
	if(tok->tokenCount < 2) return;
	unsigned int i = 0;
	while(i < tok->tokenCount && i < dbc->view->rel->fieldsUsed){
		(dbc->view->rel->fields[i]) = malloc(strlen(cmd+tok->tokens[i])+1);
		memcpy(dbc->view->rel->fields[i], cmd+tok->tokens[i], strlen(cmd+tok->tokens[i]));
		(dbc->view->rel->fields[i])[strlen(cmd+tok->tokens[i])] = '\0';
	}
}
static void printHelp(void){
	printf("help print here\n");
}
static void parseStringCommand(struct DBController *const dbc, char *const cmd){
	struct StringTokens str_tok;
	strTokenize(cmd, &str_tok);
	printf("in str %s, retrieved %u tokens\n", cmd, str_tok.tokenCount);
	printf("nextToken is %s\n", (cmd+str_tok.tokens[0]));
	const char *const carg0 = cmd+str_tok.tokens[0];
	if(strcmp((carg0),"CREATE")==0){//CREATE Relname Colnum
		dbCreateTableHandler(dbc, cmd, &str_tok);
	} else if(strcmp((carg0),"NAME")==0){
		dbNameColumns(dbc, cmd, &str_tok);
	} else if (strcmp((carg0),"SELECT")==0){//Select COLUMNS to modify
		dbSelectHandler(dbc, cmd, &str_tok);
	} else if (strcmp(carg0, "DROP")==0){//Drop current view columns
		dbDropHandler(dbc, cmd, &str_tok);
	} else if (strcmp(carg0, "INSERT")==0){ // INSERT name, col values, must match SELECT
		dbInsertHandler(dbc, cmd, &str_tok);
	} else if (strcmp(carg0, "ALTER")==0){//Select a RELATION to modify
		dbAlterHandler(dbc, cmd, &str_tok);
	}
}

void dbcControlLoop(struct DBController *const dbc){
	while(1){
		printf("Query user input:\n");
		consoleLineToBuffer(dbc->uInput, sizeof(dbc->uInput));
		printf("entered string: \n\t%s\n\tsize: %lu\n", dbc->uInput, strlen(dbc->uInput));
		if(strcmp(dbc->uInput, "exit")==0){
			return;
		} else if(strcmp(dbc->uInput, "help")==0){
			printHelp();
		} else parseStringCommand(dbc, dbc->uInput);
	}
	return;
}
struct DBController *newDBController(struct Database *currentDB){
	struct DBController *result = malloc(sizeof(struct DBController));
	result->currentDB = currentDB;
	result->view = malloc(sizeof(struct View));
	result->view->db = currentDB;
	return result;
}
