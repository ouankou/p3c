namespace header_names {
int fourth;
}

using header_names::fourth;

int q_rename_me;
namespace header_alias = header_names;

int r_rename_me;
static_assert(true, "");

int s_rename_me;
