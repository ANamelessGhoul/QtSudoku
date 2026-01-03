#pragma once

#ifndef MACROS_H
#define MACROS_H

#define STR_IMPL(x) #x
#define STR(x) STR_IMPL(x)

#ifndef ASSERT
    #ifdef _DEBUG
        #include <assert.h>// _DEBUG
        #define ASSERT(cond, msg) assert(cond && msg)
    #else // _DEBUG
        #define ASSERT(...)
    #endif  // _DEBUG
#endif // ASSERT

#ifndef DEBUG_LOG
    #ifdef _DEBUG
        #include <stdio.h>
        #define DEBUG_LOG(...) printf("[DEBUG] In file: " __FILE__ ":" STR(__LINE__) "\n" __VA_ARGS__ )
    #else // _DEBUG
        #define DEBUG_LOG(...)
    #endif 
#endif // DEBUG_LOG

#endif // MACROS_H