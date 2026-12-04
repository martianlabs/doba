<a name="writer"></a>

# Build output a piece at a time

Let's assemble a message with two writes and release the finished storage. You'll see where the bytes go when the writer hands them over.

<!-- tutorial-run -->

## Walk through the example

The example incrementally writes two byte sequences and transfers the finished
storage through `writer::release()`.

<a name="run"></a>


## Run


Run `common_writer`. It prints `first second`.

## Make it yours

Change the two pieces of text, rebuild and run again. Their combined contents should appear in the output.
