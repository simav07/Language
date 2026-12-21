#include <ctype.h>

#include "../../include/common/array.h"
#include "../../include/frontend/frontend.h"

struct OperParams {
    const char * name;
    size_t length;
};

const char FIN_SYM = '$';

const size_t MIN_TOKENS_QUANTITY = 20;

static void SetLexerError(Tokenizer * tkn) {
    tkn->state = STATE_ERROR;
}

#define TKN_ASSERT(tkn) ASSERT(tkn);            \
                        ASSERT(tkn->buffer);    \
                        ASSERT(*tkn->buffer);   \
                        ASSERT(tkn->tokens); 

#define SS(tkn) SkipSpaces(tkn)

#define ADVANCE(tkn, offset) do {       \
    const size_t step_ = (offset);      \
    *(tkn)->buffer += step_;            \
    (tkn)->cursor  += step_;            \
} while (0)

const size_t MAX_EXPR_LENGTH = 128;

static Token * CreateToken(treeNode_t * node, const size_t pos);

void SkipSpaces(Tokenizer * tkn);

// Get lexemes
static void WaitAll(Tokenizer * tkn);
static void ReadNumber(Tokenizer * tkn);
static void ReadIdentifier(Tokenizer * tkn);
static void ReadOperator(Tokenizer * tkn, const Operator * oper);
static void ReadSeparator(Tokenizer * tkn, const Separator * separator);
static void ReadComment(Tokenizer * tkn);
static void GetKeyword(Tokenizer * tkn, KeyTypes key_type);
static void GetIdentifier(Tokenizer * tkn, const char * name);

static err_t PushToken(Tokenizer * tkn, const Token * token);

KeyTypes FindKeyword(const char * word);
static const Separator * FindSeparator(const char * word);

err_t FindOperationId(operValue_t * id, const Tokenizer * tkn);

static const Operator * FindOperator(const char * word);
static const Operator * FindOperatorBySymbol(char symbol);
static const Separator * FindSeparatorBySymbol(char symbol);

err_t RunTokenizer(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    tkn->state = WAIT_ALL;

    while (tkn->state != STATE_END) {

        switch(tkn->state) {

            case (WAIT_ALL):
                WaitAll(tkn);
                break;

            case (READ_IDENTIFIER):
                ReadIdentifier(tkn);
                break;

            case (READ_NUMBER):
                ReadNumber(tkn);
                break;

            case (STATE_ERROR):
                fprintf(stderr, "Lexical error at byte %zu\n", tkn->cursor);
                return ERR_GET_LEXEME;
            default:
                return ERR_GET_LEXEME;
        }

    }
    return ERR_OK;
}

// ----------------------------------------------
// States
// ----------------------------------------------

static void WaitAll(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    SS(tkn);

    tkn->tokens[tkn->token_size].position = tkn->cursor;
    const char * curr_lexeme = *tkn->buffer;

    if (*curr_lexeme == '#') {
        ReadComment(tkn);
        return;
    }

    if (isdigit((unsigned char)*curr_lexeme)) {
        tkn->state = READ_NUMBER;
        return;
    }

    if (isalpha((unsigned char)*curr_lexeme)) {
        tkn->state = READ_IDENTIFIER;
        return;
    }

    const Operator * oper = FindOperatorBySymbol(*curr_lexeme);
    if (oper) return ReadOperator(tkn, oper);

    const Separator * separator = FindSeparatorBySymbol(*curr_lexeme);
    if (separator) return ReadSeparator(tkn, separator);

    if (*curr_lexeme == FIN_SYM || *curr_lexeme == '\0') {
        tkn->state = STATE_END;
        return;
    }

    fprintf(stderr, "Unexpected character '%c'\n", *curr_lexeme);
    tkn->state = STATE_ERROR;
}

static void ReadComment(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    const char * begin = *tkn->buffer + 1;
    size_t length = strcspn(begin, "\n");

    if (tkn->comment_size == tkn->comment_capacity) {
        Comment * comments = (Comment *)ArrayResize( tkn->comments, tkn->comment_size,
                                                &tkn->comment_capacity,
                                                sizeof(Comment), MIN_TABLE_CAPACITY);
        if (!comments) return SetLexerError(tkn);

        tkn->comments = comments;
    }

    char * text = (char *)calloc(length + 1, sizeof(char));
    if (!text) return SetLexerError(tkn);

    memcpy(text, begin, length);
    tkn->comments[tkn->comment_size++] = {text, tkn->cursor, tkn->token_size, NULL};

    ADVANCE(tkn, length + 1);
}

static void ReadIdentifier(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    const char * begin = *tkn->buffer;
    int length = 0;
    int offset = 0;

    sscanf(begin, "%*[A-Za-z_0-9]%n %n", &length, &offset);
    if (!length) return SetLexerError(tkn);

    char * name = (char *)calloc((size_t)length + 1, sizeof(char));
    if (!name) return SetLexerError(tkn);
    memcpy(name, begin, length);

    const Operator * oper = NULL;
    const Separator * separator = NULL;
    KeyTypes key_type = FindKeyword(name);
    if (key_type != KW_UNKNOWN) {
        ADVANCE(tkn, offset);
        GetKeyword(tkn, key_type);
    }
    else if ((oper = FindOperator(name)) != NULL)
        ReadOperator(tkn, oper);
    else if ((separator = FindSeparator(name)) != NULL)
        ReadSeparator(tkn, separator);
    else {
        ADVANCE(tkn, offset);
        GetIdentifier(tkn, name);
    }

    free(name);
}

static void GetIdentifier(Tokenizer * tkn, const char * name) {

    TKN_ASSERT(tkn);
    ASSERT(name);

    nameId_t newId = 0;

    err_t reg_stat = RegisterName(tkn->table, name, &newId);
    if (reg_stat != ERR_OK)
        return SetLexerError(tkn);

    treeNode_t * new_node = CreateNode(NODE_IDENTIFIER, MakeIdentifyValue(newId));
    if (!new_node)
        return SetLexerError(tkn);

    err_t set_state = SetToken(tkn, new_node);

    if (set_state != ERR_OK)
        tkn->state = STATE_ERROR;
    else
        tkn->state = WAIT_ALL;
}

static void ReadOperator(Tokenizer * tkn, const Operator * oper) {

    TKN_ASSERT(tkn);
    ASSERT(oper);

    ADVANCE(tkn, strlen(oper->name));
    treeNode_t * new_node = CreateNode(NODE_OP, MakeOperValue(oper->operation));
    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    tkn->state = WAIT_ALL;
    if (SetToken(tkn, new_node) != ERR_OK)
        tkn->state = STATE_ERROR;
}

static void ReadSeparator(Tokenizer * tkn, const Separator * separator) {

    TKN_ASSERT(tkn);
    ASSERT(separator);

    treeNode_t * new_node = CreateNode(NODE_SEPARATOR, MakeSepValue(separator->type));
    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    tkn->state = WAIT_ALL;

    if (SetToken(tkn, new_node) != ERR_OK) {
        tkn->state = STATE_ERROR;
        return;
    }
    
    ADVANCE(tkn, strlen(separator->name));
}

static void ReadNumber(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);
    ASSERT(tkn->tokens);

    int offset = 0;
    constValue_t value = 0;

    int count = sscanf(*tkn->buffer, "" CONST_TYPE " %n",
                                        &value, &offset);
    if (count != 1) {
        tkn->state = STATE_ERROR;
        return;
    }

    ADVANCE(tkn, offset);

    treeNode_t * new_node = CreateNode(NODE_CONST, MakeConstValue(value));
    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    tkn->state = WAIT_ALL;

    err_t set_stat = SetToken(tkn, new_node);
    if (set_stat != ERR_OK)
        tkn->state = STATE_ERROR;
}

static void GetKeyword(Tokenizer * tkn, KeyTypes key_type) {

    TKN_ASSERT(tkn);

    treeNode_t * new_node = CreateNode(NODE_KEYWORD, MakeKeyValue(key_type));
    tkn->state = WAIT_ALL;

    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    err_t set_stat = SetToken(tkn, new_node);

    if (set_stat != ERR_OK)
        tkn->state = STATE_ERROR;
    else
        tkn->state = WAIT_ALL;
}

// -----------------------------------------------------------
// GETTERS
// -----------------------------------------------------------

KeyTypes FindKeyword(const char * word) {

    ASSERT(word);

    for (size_t i = 0; i < KEYWORDS_SIZE; i++) {
        if (strcmp(word, KEYWORDS[i].name) == 0)
            return KEYWORDS[i].type;
    }

    return KW_UNKNOWN;
}

static const Operator * FindOperatorBySymbol(char symbol) {

    for (size_t i = 0; i < OPERATORS_SIZE; i++) {
        if (OPERATORS[i].name[0] == symbol && OPERATORS[i].name[1] == '\0')
            return &OPERATORS[i];
    }

    return NULL;
}

static const Separator * FindSeparatorBySymbol(char symbol) {

    for (size_t i = 0; i < SEPARATORS_SIZE; i++) {
        if (SEPARATORS[i].name[0] == symbol && SEPARATORS[i].name[1] == '\0')
            return &SEPARATORS[i];
    }

    return NULL;
}

static const Separator * FindSeparator(const char * word) {

    for (size_t i = 0; i < SEPARATORS_SIZE; i++) {
        if (strcmp(word, SEPARATORS[i].name) == 0)
            return &SEPARATORS[i];
    }

    return NULL;
}

static const Operator * FindOperator(const char * word) {

    ASSERT(word);

    for (size_t i = 0; i < OPERATORS_SIZE; i++) {
        if (strcmp(word, OPERATORS[i].name) == 0)
            return &OPERATORS[i];
    }

    return NULL;
}

err_t RegisterName(NameTable * table, const char * name, nameId_t * id) {

    ASSERT(table);

    if (FindIdentifierName(table, name, id)) return ERR_OK;

    if (table->size == table->capacity) {
        Name * new_table = (Name *)ArrayResize(table->names, table->size, &table->capacity,
                                          sizeof(Name), MIN_TABLE_CAPACITY);
        if (!new_table) return ERR_MEMORY;

        table->names = new_table;
    }

    char * nameCopy = strdup(name);
    if (!nameCopy) return ERR_MEMORY;
    Name new_name = {.name = nameCopy};

    table->names[table->size] = new_name;
    *id = table->size;
    table->size++;

    return ERR_OK;
}

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, NameTable * table) {

    ASSERT(tkn);
    ASSERT(source);
    ASSERT(*source);
    ASSERT(table);

    tkn->buffer = source;
    tkn->cursor = 0;
    tkn->max_size = strlen(*source);
    tkn->table = table;

    Token * tokens = (Token *)calloc(MIN_TOKENS_QUANTITY, sizeof(Token));
    if (!tokens) return ERR_TOK_CTOR;

    tkn->token_capacity = MIN_TOKENS_QUANTITY;
    tkn->token_size = 0;

    tkn->tokens = tokens;

    tkn->comments = NULL;
    tkn->comment_size = 0;
    tkn->comment_capacity = 0;

    return ERR_OK;
}

err_t TokenizerDtor(Tokenizer * tkn) {

    ASSERT(tkn);

    free((void *)tkn->tokens);
    for (size_t i = 0; i < tkn->comment_size; i++)
        free(tkn->comments[i].text);
    free(tkn->comments);

    return ERR_OK;
}

static Token * CreateToken(treeNode_t * node, const size_t pos) {

    ASSERT(node);

    Token * new_token = (Token *)calloc(1, sizeof(Token));
    if (!new_token) return NULL;

    new_token->node = node;
    new_token->position = pos;

    return new_token;
}

err_t SetToken(Tokenizer * tkn, treeNode_t * node) {

    ASSERT(tkn);
    ASSERT(node);

    Token * new_token = CreateToken(node, tkn->tokens[tkn->token_size].position);
    if (!new_token) return ERR_CREATE_TOKEN;

    return PushToken(tkn, new_token);
}

static err_t PushToken(Tokenizer * tkn, const Token * token) {

    ASSERT(tkn);
    if (tkn->token_size > tkn->token_capacity) return ERR_PUSH_TOKEN;

    if (tkn->token_size >= tkn->token_capacity - 1) {

        Token * new_tokens = (Token *)ArrayResize(tkn->tokens, tkn->token_size, &tkn->token_capacity,
                                             sizeof(Token), MIN_TOKENS_QUANTITY);
        if (!new_tokens)
            return ERR_PUSH_TOKEN;
        
        tkn->tokens = new_tokens;
    }

    tkn->tokens[tkn->token_size] = *token;
    tkn->token_size++;

    return ERR_OK;
}

// err_t PopToken()

void SkipSpaces(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    while (isspace((unsigned char)**tkn->buffer)) {
        ADVANCE(tkn, 1);
    }
}
