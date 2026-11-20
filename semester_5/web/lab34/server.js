import { mkdir, readdir, readFile, writeFile, access, unlink } from "node:fs/promises";
import { join, basename } from "node:path";
import { fileURLToPath } from "node:url";
import process from "node:process";
import express, { json } from "express";
import Ajv from "ajv";

// JSON imports in ES Modules require the 'with { type: "json" }' import attribute
import schema from "./schema.json" with { type: "json" };
import draft6Schema from "ajv/dist/refs/json-schema-draft-06.json" with { type: "json" };

const ajv = new Ajv({ allErrors: true, strict: false });
ajv.addMetaSchema(draft6Schema);
const validateTrain = ajv.compile(schema);

export function createApp({ dataDir = join(import.meta.dirname, "data", "trains") } = {}) {
  const app = express();

  async function getTrainPath(id) {
    await mkdir(dataDir, { recursive: true });
    const safeId = basename(id);
    return join(dataDir, `${safeId}.json`);
  }

  // 1. Accept header check: make sure client can receive JSON
  app.use((req, res, next) => {
    if (req.headers.accept && !req.accepts("application/json")) {
      return res.status(406).json({
        error: "Not Acceptable",
        message: "Client must accept application/json"
      });
    }

    res.type("application/json");
    next();
  });

  // 2. Parse incoming JSON body
  app.use(json({ limit: "1mb" }));

  // 3. Content-Type header check for POST and PUT
  app.use((req, res, next) => {
    if (["POST", "PUT"].includes(req.method)) {
      if (!req.is("application/json")) {
        return res.status(415).json({
          error: "Unsupported Media Type",
          message: "Request Content-Type must be application/json"
        });
      }
    }
    next();
  });

  // ==========================================
  // The 4 Basic Methods (CRUD)
  // ==========================================

  // 1. GET /api/train - List all trains
  app.get("/api/train", async (_req, res) => {
    await mkdir(dataDir, { recursive: true });
    const files = (await readdir(dataDir)).filter((file) => file.endsWith(".json"));
    const trains = await Promise.all(
      files.map(async (file) => JSON.parse(await readFile(join(dataDir, file), "utf8")))
    );
    res.json(trains);
  });

  // 2. GET /api/train/:id - Read one train by ID
  app.get("/api/train/:id", async (req, res) => {
    const filePath = await getTrainPath(req.params.id);
    try {
      const content = await readFile(filePath, "utf8");
      res.json(JSON.parse(content));
    } catch (error) {
      if (error.code === "ENOENT") {
        return res.status(404).json({ error: "Train not found" });
      }
      throw error;
    }
  });

  // 3. POST /api/train - Create a new train
  app.post("/api/train", async (req, res) => {
    const validationErrors = getValidationErrors(req.body);
    if (validationErrors) {
      return res.status(400).json({
        error: "Invalid train data",
        errorCode: "SCHEMA_VALIDATION_FAILED",
        details: validationErrors
      });
    }

    const filePath = await getTrainPath(req.body.traukinys.id);
    try {
      // flag "wx" fails with EEXIST if the file already exists
      await writeFile(filePath, `${JSON.stringify(req.body, null, 2)}\n`, { flag: "wx" });
    } catch (error) {
      if (error.code === "EEXIST") {
        return res.status(409).json({ error: "Train already exists" });
      }
      throw error;
    }

    res.status(201).json(req.body);
  });

  // 4. PUT /api/train/:id - Replace/update an existing train
  app.put("/api/train/:id", async (req, res) => {
    const validationErrors = getValidationErrors(req.body);
    if (validationErrors) {
      return res.status(400).json({
        error: "Invalid train data",
        errorCode: "SCHEMA_VALIDATION_FAILED",
        details: validationErrors
      });
    }

    if (req.body.traukinys.id !== req.params.id) {
      return res.status(400).json({
        error: "Train ID in URL does not match body",
        errorCode: "ID_MISMATCH"
      });
    }

    const filePath = await getTrainPath(req.params.id);
    try {
      await access(filePath);
    } catch (error) {
      if (error.code === "ENOENT") {
        return res.status(404).json({ error: "Train not found" });
      }
      throw error;
    }

    await writeFile(filePath, `${JSON.stringify(req.body, null, 2)}\n`);
    res.json(req.body);
  });

  // 5. DELETE /api/train/:id - Delete a train by ID
  app.delete("/api/train/:id", async (req, res) => {
    const filePath = await getTrainPath(req.params.id);
    try {
      await unlink(filePath);
    } catch (error) {
      if (error.code === "ENOENT") {
        return res.status(404).json({ error: "Train not found" });
      }
      throw error;
    }
    res.status(204).end();
  });

  // Central error handling middleware
  app.use((error, _req, res, _next) => {
    if (error.type === "entity.parse.failed") {
      return res.status(400).json({ error: "Request body must be valid JSON" });
    }
    if (error.type === "entity.too.large") {
      return res.status(413).json({ error: "Request body is too large" });
    }
    console.error(error);
    res.status(500).json({ error: "Internal server error" });
  });

  return app;
}

function getValidationErrors(data) {
  const isValid = validateTrain(data);
  if (isValid) {
    return null;
  }
  return validateTrain.errors.map(({ instancePath, message, keyword }) => ({
    path: instancePath || "/",
    keyword,
    message
  }));
}

// Start standalone server when executed directly
if (process.argv[1] && process.argv[1] === fileURLToPath(import.meta.url)) {
  const port = Number(process.env.PORT) || 3000;
  createApp().listen(port, "127.0.0.1", () => {
    console.log(`Api listening on http://localhost:${port}`);
  });
}

export default { createApp };
