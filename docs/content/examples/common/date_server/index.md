<a name="date-server"></a>

# Get a cached HTTP date

Need an HTTP date? Let's start the shared date cache, read its value and stop it again. You'll get the current date in the format HTTP expects.

<!-- tutorial-run -->

## Walk through the example

The example starts the process-wide HTTP-date cache, reads its current
29-character IMF-fixdate value, then stops it. Both lifecycle calls are
idempotent.

<a name="run"></a>


## Run


Run `common_date_server`. It prints a current HTTP date such as
`Sun, 06 Nov 1994 08:49:37 GMT`.

## Make it yours

Run the program again a few seconds later. The date should advance while keeping the same format. Look at the source to see where start and stop belong.
