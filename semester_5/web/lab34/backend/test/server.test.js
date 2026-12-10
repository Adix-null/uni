import assert from "node:assert/strict";
import fs from "node:fs/promises";
import os from "node:os";
import path from "node:path";
import { after, before, describe, test } from "node:test";
import { createApp } from "../server.js";

const train = {
  traukinys: {
    id: "LG24-A15",
    ratai: {
      gamintojas: "UAB Sunkiva",
      "medžiaga": "ER6",
      tarpas_mm: 1500,
      diametras_cm: 94.5
    },
    vagonas: [{
      id: "LT-7305",
      pagaminimo_data: "2018-02-24",
      nutraukimo_data: "2045-01-01",
      tipas: "lokomotyvas",
      svoris_t: 57,
      galia_MW: 6
    }]
  }
};

describe("train API", () => {
  let dataDir;
  let server;
  let baseUrl;

  before(async () => {
    dataDir = await fs.mkdtemp(path.join(os.tmpdir(), "train-api-"));
    server = createApp({ dataDir }).listen(0, "127.0.0.1");
    await new Promise((resolve) => server.once("listening", resolve));
    baseUrl = `http://127.0.0.1:${server.address().port}/api/train`;
  });

  after(async () => {
    await new Promise((resolve, reject) => {
      server.close((error) => (error ? reject(error) : resolve()));
    });
    await fs.rm(dataDir, { recursive: true, force: true });
  });

  test("supports creating, listing, reading, updating, and deleting trains", async () => {
    let response = await fetch(baseUrl, {
      method: "POST",
      headers: { "content-type": "application/json" },
      body: JSON.stringify(train)
    });
    assert.equal(response.status, 201);
    assert.deepEqual(await response.json(), train);

    response = await fetch(baseUrl);
    assert.deepEqual(await response.json(), [train]);

    response = await fetch(`${baseUrl}/${train.traukinys.id}`);
    assert.deepEqual(await response.json(), train);

    const updatedTrain = structuredClone(train);
    updatedTrain.traukinys.ratai.gamintojas = "Updated manufacturer";
    response = await fetch(`${baseUrl}/${train.traukinys.id}`, {
      method: "PUT",
      headers: { "content-type": "application/json" },
      body: JSON.stringify(updatedTrain)
    });
    assert.equal(response.status, 200);
    assert.deepEqual(await response.json(), updatedTrain);

    response = await fetch(`${baseUrl}/${train.traukinys.id}`, { method: "DELETE" });
    assert.equal(response.status, 204);
    response = await fetch(`${baseUrl}/${train.traukinys.id}`);
    assert.equal(response.status, 404);
  });

  test("rejects schema-invalid trains and mismatched update IDs", async () => {
    const invalidTrain = structuredClone(train);
    invalidTrain.traukinys.ratai.tarpas_mm = 999;
    let response = await fetch(baseUrl, {
      method: "POST",
      headers: { "content-type": "application/json" },
      body: JSON.stringify(invalidTrain)
    });
    assert.equal(response.status, 400);
    const body = await response.json();
    assert.equal(body.error, "Invalid train data");
    assert.equal(body.errorCode, "SCHEMA_VALIDATION_FAILED");
    assert.ok(Array.isArray(body.details) && body.details.length > 0);

    response = await fetch(`${baseUrl}/LG24-A16`, {
      method: "PUT",
      headers: { "content-type": "application/json" },
      body: JSON.stringify(train)
    });
    assert.equal(response.status, 400);
  });

  test("enforces Content-Type and Accept headers for application/json", async () => {
    let response = await fetch(baseUrl, {
      method: "POST",
      headers: { "content-type": "text/plain" },
      body: JSON.stringify(train)
    });
    assert.equal(response.status, 415);

    response = await fetch(baseUrl, {
      headers: { accept: "text/html" }
    });
    assert.equal(response.status, 406);
  });

  test("serves the favicon with an image Accept header", async () => {
    const origin = baseUrl.replace(/\/api\/train$/, "");
    const response = await fetch(`${origin}/favicon.ico`, {
      headers: { accept: "image/*" }
    });
    assert.equal(response.status, 200);
    assert.match(response.headers.get("content-type"), /image\/(x-icon|vnd\.microsoft\.icon)/);
    assert.ok((await response.arrayBuffer()).byteLength > 0);
  });
});

