struct View{
	struct Database *db;
	struct Relation *rel;
	int *selectedRows;
	int numSelectedRows;
	unsigned int *selectedColumns;
	unsigned int numSelectedColumns;
};
struct DBController{
	struct Database *currentDB;// Consider removing in favor of View
	struct View *view;
	char uInput[255];//also consider removing and including in View
};
struct DBController *newDBController(struct Database *currentDB);
void dbcControlLoop(struct DBController *const dbc);

