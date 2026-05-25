const http = require('http');
const os = require('os');

const PORT = 4000;

// Penyimpanan data sensor di memori (in-memory database)
let latestSensorData = {
    id: 1,
    temperature: 27.5,
    humidity: 60.0,
    createdAt: new Date().toISOString().replace('T', ' ').substring(0, 19)
};

let messageCount = 1;

// Fungsi untuk mendapatkan IP Local secara dinamis
function getLocalIp() {
    const interfaces = os.networkInterfaces();
    for (const name of Object.keys(interfaces)) {
        for (const net of interfaces[name]) {
            if (net.family === 'IPv4' && !net.internal) {
                return net.address;
            }
        }
    }
    return '127.0.0.1';
}

const server = http.createServer((req, res) => {
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
    res.setHeader('Access-Control-Allow-Headers', 'Content-Type');

    if (req.method === 'OPTIONS') {
        res.writeHead(204);
        res.end();
        return;
    }

    // Endpoint GET untuk mengambil data terbaru (oleh Aplikasi Android)
    if (req.url === '/api/sensor' && req.method === 'GET') {
        res.writeHead(200, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify(latestSensorData));
    } 
    // Endpoint POST untuk menerima data dari Arduino / ESP
    else if (req.url === '/api/sensor' && req.method === 'POST') {
        let body = '';
        req.on('data', chunk => {
            body += chunk.toString();
        });
        
        req.on('end', () => {
            try {
                const data = JSON.parse(body);
                
                if (data.temperature !== undefined && data.humidity !== undefined) {
                    messageCount++;
                    const now = new Date();
                    const formattedDate = now.getFullYear() + '-' + 
                        String(now.getMonth() + 1).padStart(2, '0') + '-' + 
                        String(now.getDate()).padStart(2, '0') + ' ' + 
                        String(now.getHours()).padStart(2, '0') + ':' + 
                        String(now.getMinutes()).padStart(2, '0') + ':' + 
                        String(now.getSeconds()).padStart(2, '0');

                    latestSensorData = {
                        id: messageCount,
                        temperature: parseFloat(data.temperature),
                        humidity: parseFloat(data.humidity),
                        createdAt: formattedDate
                    };

                    console.log(`[POST] Data Baru Diterima: Temp=${latestSensorData.temperature}°C, Hum=${latestSensorData.humidity}%, Waktu=${latestSensorData.createdAt}`);
                    
                    res.writeHead(200, { 'Content-Type': 'application/json' });
                    res.end(JSON.stringify({ status: 'success', message: 'Data updated successfully' }));
                } else {
                    res.writeHead(400, { 'Content-Type': 'application/json' });
                    res.end(JSON.stringify({ status: 'error', message: 'Missing temperature or humidity' }));
                }
            } catch (error) {
                res.writeHead(400, { 'Content-Type': 'application/json' });
                res.end(JSON.stringify({ status: 'error', message: 'Invalid JSON body' }));
            }
        });
    } else {
        res.writeHead(404, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify({ message: 'Endpoint tidak ditemukan' }));
    }
});

server.listen(PORT, '0.0.0.0', () => {
    const localIp = getLocalIp();
    console.log(`[IoT Mock Server] Berjalan di port ${PORT}`);
    console.log(`Akses lokal (GET)  : http://localhost:${PORT}/api/sensor`);
    console.log(`Akses jaringan (GET): http://${localIp}:${PORT}/api/sensor`);
    console.log(`Akses POST Arduino  : http://${localIp}:${PORT}/api/sensor`);
});
