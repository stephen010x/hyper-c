

Alright, so the lexer will output a bunch of tokens, and it will also output a token string for parsing. The index into the token string will be the index into the real token list, but for parsing all we really need is special short descriptors of the token itself. That is, the token type and some token id. So each token flag will just be two bytes.

This will of course all be recursive descent with some lookahead.




So we now have tokens. What process loop should be done here.

We read a token, which could have recursive meaning. Like an int or something. We read an int, we say it is an int. The next token can combine itself with the previous token to create a more advanced type of token.

We could create a sort of tree list, or something like a function for each token or each type of token, which for each function we will branch based off of the previous token, and each function also controls the token list. The goal is to build up to a translation unit.

The best way to handle this is systematically, rather than simply intuitively.


The alternative to this is the tree-like route. However due to recursion this is starting to feel significantly harder to me. Like, we read an int. Then what?




Anyway, what are all of our relevant tokens / token classes?

Tokens:
    TOKEN_NULL
    TOKEN_KEYWORD
    TOKEN_PUNCTUATOR
    TOKEN_IDENTIFIER
    TOKEN_CONSTANT

Keywords:
      alignas       do            int           struct         while
      alignof    double          long           switch       _Atomic
       auto       else         nullptr      thread_local     _BitInt
       bool       enum        register           true        _Complex
       break     extern       restrict         typedef      _Decimal128
       case       false         return          typeof       _Decimal32
       char       float          short      typeof_unqual    _Decimal64
       const       for          signed           union        _Generic
    constexpr     goto          sizeof        unsigned       _Imaginary
     continue       if          static           void         _Noreturn
      default    inline     static_assert     volatile



Let us just have a function for all of them. And the invalid ones will complain as they know there should be a token behind them.



So lets say we have an int.
The best part about this reverse method is we can still use the C standard parsing definitions. We just apply them in reverse.

So what rules get included in an int?


type-specifier:
    void
    char
    short
    *int*
    long
    float
    double
    signed
    unsigned
    _BitInt ( constant-expression )
    bool
    _Complex
    _Decimal32
    _Decimal64
    _Decimal128
    atomic-type-specifier
    struct-or-union-specifier
    enum-specifier
    typedef-name
    typeof-specifier


And thats it. We know it is a type specifier. However, we should check to see if a type specifier by itself can become other things. 
Also, we should allow token superposition, where it basically has more than one token interpretation until proven otherwise. So the tokens group can have multiple possible classes. And the next token will group itself it it is compatable with at least one of them. The superposition will also probably collapse into a single state.

Anyway, here are these:

type-specifier-qualifier:
    *type-specifier*
    type-qualifier
    alignment-specifier

declaration-specifier:
    storage-class-specifier
    *type-specifier-qualifier*
    function-specifier


To handle this type of type recursion, I can probably just create a function for checking if something is a *declaration-specifier*, which will then just recursively call to check downwards. And then hopefully optimization can handle redundant recursion and collapse that.




Something I do wonder is if I should use recursive functions with an output system, that can output a tree, or just direct code. That sounds like a good idea. It save structures, heap allocations, and the stack can rather efficiently handle something like a variable sized array of possible types.


