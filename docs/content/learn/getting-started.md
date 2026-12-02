# Get your first reply

<a name="getting-started"></a>
<a name="before-you-start"></a>
<a name="under-the-hood"></a>

Let's get a server talking. You'll build a small example, send it a request, then change the reply. By the end, you'll have a working HTTP/1.1 server over TCP.

Prefer your own wire format? You can start with [a custom protocol](../extend/protocols.md) instead. HTTP is one of doba's included engines.

## Get the code

You'll need **Git**, **CMake 3.20 or newer**, a **C++20 compiler**, and **curl**. On Windows, open a Visual Studio developer terminal. Plain TCP needs no OpenSSL.

```sh
git clone https://github.com/martianlabs/doba.git
cd doba
```

Already have the checkout? Open a terminal in its root folder. Keep using that folder for the rest of this path.

<!-- tutorial-run -->

## Say hello

In your second terminal, send a request:

```sh
curl -i http://127.0.0.1:8080/hello
```

You should get **200 OK** and the body **ok**. That's your first reply. Try `/missing` too: no handler matches it, so you'll get **404 Not Found**.

## Meet the handler

Open **examples/http/v11/hello_world/main.cpp**. Here's the actual example you're running:

<!-- include-source: examples/http/v11/hello_world/main.cpp -->

The handler answers **GET /hello**. It sets a status, adds headers and gives the response a body. **http_server<>** pairs the HTTP engine with TCP; **start()** opens the listener and **signaler::wait()** keeps this little program alive.

## Make it yours

Change **set_body("ok")** to **set_body("Hello from my server!")** in the source. Stop the server, repeat the build command above, start it again and send the same request. Your new message should come back.

If the server cannot listen, check whether another program has port **8080**. Stop it, or change the port in the example and use that port in curl too.

Ready for more than one reply? In the next step, you'll give different requests different jobs.
