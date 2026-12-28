// Comments behind the head of a statement belong to its body.

int count(int n) {
  int result = 0;
  while (n > 3) { // head: while
    --n;
  } // end: while
  if (n) { // head: if
    ++result;
  } else { // head: else
    --result;
  } // end: if
  for (int i = 0; i < 3; ++i) { // head: for
    ++result;
  } // end: for
  do { // head: do
    --n;
  } while (n > 0); // end: do
  switch (n) { // head: switch
  case 0: { // head: case
    ++result;
  }
  }
  try { // head: try
    ++result;
  } catch (int error) { // head: catch
    result += error;
  } // end: catch
  if (n) // head: single
    ++result; // end: single
  else // head: other
    --result; // end: other
  while (n < 0) // head: loop
    ++n; // end: loop
  result = 5; if (n == 0) { // head: same line
    ++result;
  }
  while (n > 0) { // head: empty
  }
  return result; // end: return
}
