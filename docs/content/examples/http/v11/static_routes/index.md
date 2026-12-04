# Give each request a job

<a name="static-routes"></a>
<a name="routes"></a>
<a name="try-it"></a>

Your first server answered one URL. Now let's give the same URL different jobs: list resources, create one, replace one, or delete one. You'll see how the HTTP method chooses the handler.

If you're joining here, [get the checkout](../../../../learn/getting-started.md#get-the-code) first. This tutorial runs its own example; stop the previous server before starting it.

<!-- tutorial-run -->

## Ask for the list

```sh
curl -i http://localhost:8080/resources
```

You should get **200 OK** and **resource list**. Open the complete source linked above and find the **GET /resources** handler: that's the code that made the reply.

Here is that part of the checked-in example:

<!-- include-source: examples/http/v11/static_routes/main.cpp#get-handler -->

## Give the other methods a try

```sh
curl -i -X POST http://localhost:8080/resources
curl -i -X PUT http://localhost:8080/resources
curl -i -X DELETE http://localhost:8080/resources
```

Look for **201 Created** and **Location: /resources/1** after POST, **resource replaced** after PUT, and **204 No Content** with no body after DELETE.

These handlers return fixed responses; there's no database behind them. You're learning how to choose a handler, not building persistent storage yet.

## Make it yours

Change the GET handler's body to **my resource list**, rebuild and restart. GET should change; POST should still return its original reply. Each method/path pair has its own handler.

Next, you'll let a client pass values in the URL.
