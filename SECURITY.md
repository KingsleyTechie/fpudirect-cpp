# Security Policy

## Supported versions

| Version | Supported |
|---------|-----------|
| 1.0.x   | yes       |

## Reporting a vulnerability

fpudirect executes hand written inline assembly and is intended for numerical
software, including medical software, where a wrong bound can matter. Please
report suspected vulnerabilities or silent correctness failures **privately**
through GitHub's *Report a vulnerability* button on the Security tab of this
repository, not in a public issue.

Include the compiler and version, build options (especially -march and -O), CPU model (`lscpu`) and a
minimal program. You will receive an acknowledgement within seven days.

## Scope

* A directed operation or interval result that does not enclose the exact value.
* A function that leaves MXCSR or the x87 control word modified.
* Any undefined behaviour in the header.
