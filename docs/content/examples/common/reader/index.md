<a name="reader"></a>

# Read bytes a little at a time

Let's read a short message in two-byte blocks. You'll use a reader over bytes owned by the caller, then check when you've reached the end.

<!-- tutorial-run -->

## Walk through the example

The example creates a non-owning `reader` over stable caller storage and reads
it in two-byte blocks. The source bytes must outlive the reader.

<a name="run"></a>


## Run


Run `common_reader`. It prints `doba` and exits after `eof()` becomes true.

## Make it yours

Change the source message, rebuild and run again. Check that the whole message prints even when its length is not a multiple of two. Keep the source storage alive while the reader uses it.
