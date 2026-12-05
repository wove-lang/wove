# Typed integer receivers

`values.wove` compares literal receivers with canonical operations at each target-supported 8–128-bit signed and unsigned width. It covers both zero-argument forms, signed minima, unsigned maxima, decimal/hex/binary/separated spellings, wrapping, checked arithmetic, noncommutative order, a once-only call and conversion chains. Existing float tokens remain ordinary literals.

The rejected cases retain exact literal-prefix diagnostics, exact operand types, operation arity and the existing rejection of single-atom grouping and float-literal receivers. No new arithmetic, floating syntax or grouping is admitted.

The 256-bit companion lives in `../int256/literal-receivers.wove`: that suite's existing real target probe selects C23 native execution or the capability failure. The seed fixture admits only the decimal/hex types needed by compiler source.
