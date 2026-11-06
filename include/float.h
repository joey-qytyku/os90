/*  Be aware, old GCC did not have arbitrary percision float support.
    THis means constants may not be accurate. Use default defines
    wherever possible.

    DJGPP uses extern variables. I can use static const variables
    and hope GCC folds them (even if not, it costs little).
    */

