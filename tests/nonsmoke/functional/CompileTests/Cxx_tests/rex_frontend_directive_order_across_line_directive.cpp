// A `#line` directive gives the pragma after it a logical line that comes
// before everything above it.  Comments and directives are still placed by
// where they are written.
// rex_directive_order_before_namespace
namespace rex_directive_order {
int rex_value;
}
#line 1 "rex_directive_order_renamed.cpp"
#pragma rex_directive_order_marker
int rex_directive_order_after;
