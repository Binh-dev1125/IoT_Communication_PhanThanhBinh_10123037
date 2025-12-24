const express = require("express");
const http = require("http");
const { Server } = require("socket.io");
const { SerialPort } = require("serialport");
const { ReadlineParser } = require("@serialport/parser-readline");
const cors = require("cors");

const app = express();
app.use(express.json());
app.use(cors());

const parser = new ReadlineParser({ delimiter: "\r\n" });

const server = http.createServer(app); 
const io = new Server(server, {
  cors: { origin: "*" }
});

let port;
let isOpen = false;

parser.on("data", (data) => {
  console.log("Dữ liệu nhận được:", data);
  const values = data.split(",");
  if (values.length === 2) {
    io.emit("sensorUpdate", {
      temp: values[0],
      humi: values[1],
      time: new Date().toLocaleTimeString()
    });
  }
});

app.post("/connect", (req, res) => {
    if (isOpen) {
        return res.json({ status: "OK", msg: "Đã kết nối rồi!" });
    }

    port = new SerialPort({ 
        path: "COM2", 
        baudRate: 9600 
    }, (err) => {
        if (err) {
            console.log("Lỗi mở cổng:", err.message);
            return res.status(500).json({ status: "ERROR", msg: err.message });
        }
    });

    port.pipe(parser);

    port.on("open", () => {
        isOpen = true;
        console.log("COM2 đã mở thành công!");
    });

    port.on("close", () => {
        isOpen = false;
        console.log("Cổng Serial đã đóng.");
    });

    res.json({ status: "OK" });
});

// ==== CONNECT ARDUINO ====
app.post("/connect", (req, res) => {
  if (isOpen) return res.json({ status: "OK" });

  port = new SerialPort({
    path: "COM2",
    baudRate: 9600,
  });

  port.on("open", () => {
    isOpen = true;
    console.log("COM2 opened!");
  });

  return res.json({ status: "OK" });
});

// ==== SEND LED COMMAND ====
app.post("/led", (req, res) => {
  const { command } = req.body;
  if (!isOpen) return res.json({ status: "ERROR", msg: "Port not open" });

  port.write(command);
  console.log("Sent:", command);
  res.json({ status: "OK" });
});

// ==== DISCONNECT ====
app.post("/disconnect", (req, res) => {
  if (port && isOpen) {
    port.close();
    isOpen = false;
    console.log("COM2 closed!");
  }
  res.json({ status: "OK" });
});

app.use(express.static("public"));

server.listen(3000, () => console.log("Server running at http://localhost:3000"));
