// A friend of a class in a header can introduce a tag.
struct HeaderClass {
  friend int header_one(struct rex_header_tag *);
  friend int header_two(struct rex_header_tag *),
      header_three(struct rex_other_tag *);
  friend struct rex_result_tag *header_four(int);

private:
  int value = 1;
};
int header_one(struct rex_header_tag *);
