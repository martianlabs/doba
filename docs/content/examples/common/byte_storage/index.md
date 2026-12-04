<a name="byte-storage"></a>

# Let larger data spill to a file

Let's write twelve bytes into storage with a four-byte memory threshold. You'll read the same message back after the storage spills to a temporary file.

<!-- tutorial-run -->

## Walk through the example

The example writes 12 bytes to `byte_storage` with a four-byte spill
threshold. The second write moves the accumulated storage to a temporary file
without changing the read API.

<a name="run"></a>


## Run


Run `common_byte_storage`. It prints:

```text
doba storage
```

## Make it yours

Raise the four-byte threshold above twelve, rebuild and run again. The printed message should stay the same; only its storage changes.
