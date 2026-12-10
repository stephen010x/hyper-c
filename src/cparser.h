// https://port70.net/~nsz/c/c23/n3220.html#A.1

#ifndef CPARSER_H
#define CPARSER_H

#include <stdint.h>
#include <stdbool.h>
#include "toolbox/macros.h"
#include "clexer.h"


// this is where callbacks to all the generator functions go
typedef struct {
    
} genstate_t;


// TODO: maybe rename this cparser_state_t?
// How about this just gets set manually
typedef struct {
    // Set manually
    clexstate_t *restrict lstate;
    genstate_t *restrict gen;
    FILE *restrict out;

    // backend stuff
    refstack_t *restrict ref;
} cparsestate_t;


// So basically this is a linked list tree. Siblings link to each-other, and so do parents
// link to children, creating basically a dynamic 2d structure.
// We can just check through variables this way too.
// Though to speed things up, I should probably separate certain types into their own linked lists.
// Like, I guess not types, but refs. References that identifiers reference. It could be a type or var.
// The reftable also needs to be stack based.
typedef struct {
    refstack_t *restrict refstack_label;
    refstack_t *restrict refstack_tags;
    refstack_t *restrict refstack_ident;
    syntax_t *restrict sibling;
    syntax_t *restrict child;
} syntax_t;


// refstack is a linked stack to not have to deal with allocations
// it does make it more costly to free and potentially navigate though.
// but hopefully not by much.
// It probably needs to be linked both ways. Linked up for variable
// scope priority, and linked down for freeing.
// Then again, if it is a stack, then it should probably
// free itself, so lets just link it up for now.
// As for the hash table, FNV-1a was a recommended hash for short string identifiers.
// Note for a hash table, the hash key can be larger than the table. So we can compare hash keys
// before needing to compare the actual longer keys.
typedef struct {
    refstack_t *restrict parent;
    // phashtable_t *refs;
    refnode_t *restrict refs;
} refstack_t;



union {
    REF_FUNCTION = 1,
    REF_POINTER = 1,
    ... etc
};
// typedef int32_t reftype_t;



// this is a placeholder until I implement a working hash table
typedef struct {
    uint64_t hash;  // for quicker false comparisons
    slice_t name;
    slice_t value;
    refnode_t *restrict next;
    reftype_t *restrict type;
} refnode_t;



// this is a recursive type structure
// not sure how it will look yet. I will add on to it
// when I get to the types
typedef struct {

} reftype_t;




// TODO: implement this into the lexer
typedef struct {
    const char *str;
    size_t len;
} slice_t;








// void cparser_init(cparsestate_t *state, clexstate_t *lstate, genstate_t *gen, FILE *out);
void parse(cparsestate_t *restrict state);


#endif /* #ifndef CPARSER_H */
