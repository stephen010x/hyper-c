// https://port70.net/~nsz/c/c23/n3220.html#A.1

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#include "toolbox/debug.h"
#include "clexer.h"
#include "cparser.h"

#ifdef __OPTIMIZE_SIZE__
#undef __inline__
#define __inline__ static inline
#endif





enum {
    
    UNSPECIFIED_KEYWORD = 0,
    
    TYPE_SPECIFIER,
    TYPE_QUALIFIER,
    // TYPE_SPECIFIER_OR_QUALIFIER,
    PARTIAL_TYPE_SPECIFIER,
    PARTIAL_TYPE_SPECIFIER_AND_QUALIFIER,
    STORAGE_CLASS_SPECIFIER,
    FUNCTION_SPECIFIER,
    // ALIGNMENT_SPECIFIER,

    PREDEFINED_CONSTANT,
    // CONTROL_PREDICATE,
    SELECTION_PREDICATE,
    ITERATION_PREDICATE,
    JUMP_PREDICATE,
}




// uint8_t specifier_qualifier_map[] {
uint8_t keyword_type_map[] {
    [KTOKEN_AUTO]           = STORAGE_CLASS_SPECIFIER,
    [KTOKEN_CONSTEXPR]      = STORAGE_CLASS_SPECIFIER,
    [KTOKEN_EXTERN]         = STORAGE_CLASS_SPECIFIER,
    [KTOKEN_REGISTER]       = STORAGE_CLASS_SPECIFIER,
    [KTOKEN_STATIC]         = STORAGE_CLASS_SPECIFIER,
    [KTOKEN_THREAD_LOCAL]   = STORAGE_CLASS_SPECIFIER,
    [KTOKEN_TYPEDEF]        = STORAGE_CLASS_SPECIFIER,

    [KTOKEN_VOID]       = TYPE_SPECIFIER,
    [KTOKEN_CHAR]       = TYPE_SPECIFIER,
    [KTOKEN_SHORT]      = TYPE_SPECIFIER,
    [KTOKEN_INT]        = TYPE_SPECIFIER,
    [KTOKEN_LONG]       = TYPE_SPECIFIER,
    [KTOKEN_FLOAT]      = TYPE_SPECIFIER,
    [KTOKEN_DOUBLE]     = TYPE_SPECIFIER,
    [KTOKEN_SIGNED]     = TYPE_SPECIFIER,
    [KTOKEN_UNSIGNED]   = TYPE_SPECIFIER,
    [KTOKEN_BOOL]       = TYPE_SPECIFIER,
    [KTOKEN_COMPLEX]    = TYPE_SPECIFIER,
    [KTOKEN_DECIMAL32]  = TYPE_SPECIFIER,
    [KTOKEN_DECIMAL64]  = TYPE_SPECIFIER,
    [KTOKEN_DECIMAL128] = TYPE_SPECIFIER,
    
    [KTOKEN_BITINT]         = PARTIAL_TYPE_SPECIFIER,
    [KTOKEN_ATOMIC]         = PARTIAL_TYPE_SPECIFIER_AND_QUALIFIER,
    [KTOKEN_STRUCT]         = PARTIAL_TYPE_SPECIFIER,
    [KTOKEN_UNION]          = PARTIAL_TYPE_SPECIFIER,
    [KTOKEN_ENUM]           = PARTIAL_TYPE_SPECIFIER,
    [KTOKEN_TYPEOF]         = PARTIAL_TYPE_SPECIFIER,
    [KTOKEN_TYPEOF_UNQUAL]  = PARTIAL_TYPE_SPECIFIER,

    [KTOKEN_INLINE]     = FUNCTION_SPECIFIER,
    [KTOKEN_NORETURN]   = FUNCTION_SPECIFIER,
    
    [KTOKEN_CONST]      = TYPE_QUALIFIER,
    [KTOKEN_RESTRICT]   = TYPE_QUALIFIER,
    [KTOKEN_VOLATILE]   = TYPE_QUALIFIER,
    // [KTOKEN_ATOMIC]     = TYPE_QUALIFIER,    

    [KTOKEN_FALSE]      = PREDEFINED_CONSTANT,
    [KTOKEN_TRUE]       = PREDEFINED_CONSTANT,
    [KTOKEN_NULLPTR]    = PREDEFINED_CONSTANT,

    [KTOKEN_WHILE]  = ITERATION_PREDICATE,
    [KTOKEN_DO]     = ITERATION_PREDICATE,
    [KTOKEN_FOR]    = ITERATION_PREDICATE,
    
    [KTOKEN_IF]     = SELECTION_PREDICATE,
    [KTOKEN_SWITCH] = SELECTION_PREDICATE,
    
    [KTOKEN_GOTO]       = JUMP_PREDICATE,
    [KTOKEN_CONTINUE]   = JUMP_PREDICATE,
    [KTOKEN_BREAK]      = JUMP_PREDICATE,
    [KTOKEN_RETURN]     = JUMP_PREDICATE,
    
    [KTOKEN_ELSE]           = UNSPECIFIED_KEYWORD,
    [KTOKEN_CASE]           = UNSPECIFIED_KEYWORD,
    [KTOKEN_DEFAULT]        = UNSPECIFIED_KEYWORD,
    [KTOKEN_ALIGNAS]        = UNSPECIFIED_KEYWORD,
    [KTOKEN_ALIGNOF]        = UNSPECIFIED_KEYWORD,
    [KTOKEN_SIZEOF]         = UNSPECIFIED_KEYWORD,
    [KTOKEN_STATIC_ASSERT]  = UNSPECIFIED_KEYWORD,
    [KTOKEN_ATTRIBUTE]      = UNSPECIFIED_KEYWORD,
    [KTOKEN_IMAGINARY]      = UNSPECIFIED_KEYWORD,
}




__inline__ bool is_token_keyword(token_t *token, ktoken_id_t id) {
    return (token->type == TOKEN_KEYWORD) && (token->tid == id);
}

__inline__ bool is_token_punctuator(token_t *token, ptoken_id_t id) {
    return (token->type == TOKEN_PUNCTUATOR) && (token->tid == id);
}

__inline__ bool is_token_identifier(token_t *token) {
    return token->type == TOKEN_IDENTIFIER;
}

__inline__ bool is_token_constant(token_t *token) {
    return token->type == TOKEN_CONSTANT;
}

__inline__ bool is_token_sstring(token_t *token) {
    return (token->type == TOKEN_CONSTANT) &&
           (token->tid == CONST_STRING) &&
           ((token->flags & TFLAG_STRING_MASK) == TFLAG_STRING_S);
}






// void cparser_init(cparsestate_t *state, clexstate_t *lstate, FILE *out) {
//     *state = (cparsestate_t){
//         .lstate = lstate,
//         genstate_t *restrict gen;
//         FILE *restrict out;
//     };
// }


/* PLANNING
 * 
 *

    So lets start planning this, because this is going to get difficult.

    Stuff like attribute specifiers should just be consumed outright and added to the state,
    And not affect which path to go. And instead a path can check if specifiers were added, and then
    error if so.

    Anyhow, it looks like everything on the global level starts with a declaration.
    So, we just need to determine what type of declaration.
    Actually, it looks like everything just starts with a declaration keyword sequence.
    So we can just start off with consuming attributes and declaration keywords.
    The only exception to this is the _Static_assert keyword.

    Since we are guarenteed declarations, I should have a function called parse_declaration
    that has no checks, because it is guarenteed to work.
    
    TRANSLATION UNIT
        FUNCTION DEFINITION
            ATTRIBUTE-SPECIFIER-SEQUENCE(OPT) DECLARATION_SPECIFIERS DECLARATOR FUNCTION-BODY
        DECLARATION
            DECLARATION_SPECIFIERS INIT-DECELARATOR-LISTOPT ;
            ATTRIBUTE_SPECIFIER_SEQUENCE DECLARATION_SPECIFIERS INIT-DECLARATOR-LIST ;
            STATIC_ASSERT-DECLARATION

    //// DECLARATIONS
    //// function
    // attribute-specifier-sequence(opt) declaration-specifiers declarator function-body
    
    //                                   declaration-specifiers init-declarator-list(opt) ;
    // attribute-specifier-sequence      declaration-specifiers init-declarator-list ;

    So what are the distinct tokens we can hit here? We can hit an early semicolon, which marks it as
    basically the whole declaration. We can hit a comma, which marks it as multiple declarations, but
    not a function, and we can hit... ahh, this gets deep fast. Maybe I should just have one function
    depth for each token or something.

    Lets just recurse til we hit our first token here, excluding tokens that are all shared.

    
    function-definition:
        attribute-specifier-sequenceopt declaration-specifiers declarator function-body
    declaration:
                                        declaration-specifiers init-declarator-listopt ;
        attribute-specifier-sequence    declaration-specifiers init-declarator-list ;
        [!] static_assert-declaration


    function-definition:
        ... declarator function-body
    declaration:
        ... init-declarator-listopt ;
        ... init-declarator-list ;

    function-definition:
        ... function-declarator compound-statement
    declaration:
        ... ;
        ... declarator ;
        ... declarator = initializer ;
        ... declarator, declarator = initializer, ... ;


    Alright, so how about this. We check for early semicolon, if not
    we parse one declarator. Check for function body opening {
    If not, we parse declarator list.

    Something to note though, I should consider a return value.
    Then again, I guess I am in syntax tree thinking mode. 
    But the idea was that I should maybe merge a token and other things like statements
    and declarators.
    For instance, right now I can parse a guarented declarator, and then move on to the next thing,
    which implies a return value rather than recursion.

    I don't imagine one can get away with just direct parsing. There has to be at least some sort of
    tree going on, right? Like, say a conditional statement. Unless I can determine each part as
    independant of each-other, aside from setting states in the state machine. But even then that
    might only recurse down, and not back up.
    However, consider how complex C types can get, and that they are basically recursive. So that
    I think requires a return value.

    So maybe I should build this such that it is capable of building a syntax tree, but I can still have it
    generate on the fly when it has enough context to.
    Something to note though is that it is probably easiest to perform optimizations on a syntax tree.
    So I am thinking that maybe I should add the option to just parse the whole syntax tree at once.
    Perhaps depending on what generator functions you specify. And if they are null it doesn't worry 
    about it.

    Alright then, so syntax tree. So I would need functions where I pass in a token, and it returns
    a syntax node which can be a tree.
 *
 */







// So tinyc evidently uses a bottom-up generation model, which is pretty lightweight. The only structure
// that probably needs to be created is one keeping track of variables. Otherwise apparently C is capable
// of generating rather cleanly via use of a state machine, sequential generation, and backpatching.
// But in other words there is absolutely no generation of a syntax tree, aside from complex variable
// definitions.

// TODO: for the final version of this parser, I can just have the parser completely regenerate the tokens
// from memory. The only thing it couldn't recreate is the whitespace basically. Which is fine.
// And then it will only do an actual parse on hyper structures. Which will be written to a separate buffer in memory and then compiled, and then dumped back into the output file.

void parse(cparsestate_t *restrict state) {
    // declaration_t declare;

    for (; something something;) {
        parse_next_declaration(state);
        // parse_next_declaration(state, &declare);
        // declaration_verify(state, &declare);
        // declaration_generate(state, &declare);
    }
}





// Whenever a parse_next function is ran, consider it to consume all the tokens
// passed by the caller scope.
// TODO: Should I instead have it replace the token in the caller scope?
void parse_next_declaration_definition(cparsestate_t *restrict state) {
    token_t *token;

    // get next token
    next_token(state->lstate, &token);

    // check for static assert declaration
    if (is_next_static_assert(token)) {
        parse_static_assert_declaration(state, token);
        return;
    }

    // consume declaration specifiers and attribute specifiers
    // TODO: alternatively, I could just do a recursive call to parse_next_declaration
    //       for token replenishment.
    while (is_next_declaration_specifier(token) || is_next_attribute_specifier(token)) {
        if (is_next_declaration_specifier(token))
            parse_next_declaration_specifier(state, token);

        if (is_next_attribute_specifier(token))
            parse_next_attribute_specifier(state, token);

        // replace token
        next_token(state->lstate, &token);
    }

    // check for early semicolon
    // The reason this is allowed is because one can declare custom declaration 
    // specifiers, like structs.
    if (is_token_punctuator(token, PTOKEN_SEMICOLON))
        return;

    // parse optional pointer
    if (is_token_punctuator(token, PTOKEN_STAR))
        parse_next_pointer(state);

    // consume declarator
    parse_next_declarator(state);
}



/*
    I need to reconsider my structure for this here. First off, I cant afford
    consuming tokens before I know what type of token it is. Or I can, but if so
    I would need two token cnsumption strings. One for detection, and another for
    parsing. For detection it would basically be a tree literal detection, where we
    check literal tokens until we arrive on a parse. Although, the problem with that 
    is that since this is top down with lookahead, that we can advance really far
    before hitting a certain path. Then again, maybe not with good enough organization
    It isn't like I need to process an entire function body before knowing that I am
    processing a function.

    First off, declaration vs definition.

    Alternatively, 
    What if I have parsers that DO return something, and it can return
    more than one type of thing. 
    For instance, I know that the next thing can be one of several things, so 
    I make a function for that, and it returns one of those things.
    For instance, parsing either declarator or init-declarator
    Or perhaps, I have a function that parses a complex declarator, which could be
    an init-declarator, or a declarator initilizer, or a function declarator, etc.
    It parses that, returns it, and then I can use that type to decide what to parse
    next.

    Do I need bottom up parsing?
    I mean, it is fast enough. I should probably do some mix of hand bottom up. Right?
    After all, there is declarators that are left and recursive.
*/






/*

How about this?
What if I more closely follow the standard grammar
And have it so that a rule is responsible for parsing shared grammar. And then 
once that is done then we split off into the sub-rules, etc.

external-declaration
    function-definition
    declaration

function-definition
    attribute-specifier-sequenceopt declaration-specifiers declarator function-body
declaration
                                    declaration-specifiers init-declarator-listopt ;
    attribute-specifier-sequence    declaration-specifiers init-declarator-list ;
    static_assert-declaration

init-declarator-list
    init-declarator
    init-declarator , init-declarator
    
inti-declarator
    declarator
    declarator = initializer


Say, what if I have variables existing on the stack? Can that be done? I guess not, unless... Unless I parse each declaration as a stack rather than in a loop.
Hmm... I do rather like that idea. Although, thousands of declarations might strain that. Unless it gets optimized of course.

Nested calls that handle the rest of the token dont need a return value.
However, calls that parse known pieces of the text should return something.

*/
