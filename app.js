const pdfjsLib = window['pdfjs-dist/build/pdf'];
pdfjsLib.GlobalWorkerOptions.workerSrc = 'https://cdnjs.cloudflare.com/ajax/libs/pdf.js/3.4.120/pdf.worker.min.js';


let pdfDoc = null;
let selectedFile = null; // Store the file globally for the button click
const canvas = document.getElementById('pdf-canvas');
const ctx = canvas.getContext('2d');

// 1. Handle File Selection and Rendering
document.getElementById('upload-pdf').addEventListener('change', async (e) => {
    selectedFile = e.target.files[0];
    if (!selectedFile) return;

    const reader = new FileReader();
    reader.onload = async function() {
        const typedarray = new Uint8Array(this.result);
        pdfDoc = await pdfjsLib.getDocument(typedarray).promise;
        renderPage(1); // Show the first page
        
        // Visual feedback that file is ready
        console.log("PDF loaded and ready for analysis.");
        
    };
    reader.readAsArrayBuffer(selectedFile);
    
});

// 2. Dedicated Button for AI Analysis
// Assumes you have <button id="analyze-btn"> in your HTML
document.getElementById('analyze-btn').addEventListener('click', async () => {
    if (!selectedFile) {
        alert("Please select a PDF first!");
        return;
    }

    // Show loading state
    document.getElementById('risk-value').innerText = "Analyzing...";
    
    const formData = new FormData();
    formData.append("file", selectedFile);

    try {
        const response = await fetch('/analyze', { 
            method: 'POST', 
            body: formData 
        });

        if (!response.ok) throw new Error("Server error");

        const data = await response.json();
        displayAnalysis(data);
    } catch (error) {
        console.error("Upload failed:", error);
        document.getElementById('risk-value').innerText = "Error";
    }
});

async function renderPage(num) {
    const page = await pdfDoc.getPage(num);
    const viewport = page.getViewport({ scale: 1.5 });
    canvas.height = viewport.height;
    canvas.width = viewport.width;

    await page.render({ canvasContext: ctx, viewport: viewport }).promise;
}
function formatNegotiationTips(text) {
    const container = document.getElementById('tips-container');
    container.innerHTML = ""; // Clear current text

    // Split the text into lines/points
    const points = text.split('\n');

    points.forEach(point => {
        if (point.trim() === "") return;

        const p = document.createElement('div');
        p.style.padding = "8px";
        p.style.marginBottom = "5px";
        p.style.borderRadius = "5px";
        p.style.borderLeft = "4px solid";

        // Logic for Red (Critical) vs White (Normal)
        if (point.toUpperCase().includes("Critical") || point.includes("!!!")) {
            p.style.background = "#fff1f0"; // Light red background
            p.style.color = "#d9534f";      // Red text
            p.style.borderLeftColor = "#d9534f";
            p.innerHTML = "<strong>● " + point + "</strong>";
        } else {
            p.style.background = "#ffffff"; // White background
            p.style.color = "#333";         // Dark text
            p.style.borderLeftColor = "#ccc";
            p.style.boxShadow = "0 1px 3px rgba(0,0,0,0.1)";
            p.innerHTML = "○ " + point;
        }

        container.appendChild(p);
    });
}

// Inside your Analyze button click listener:
// .then(data => {
//    document.getElementById('risk-value').innerText = data.risk_score;
//    formatNegotiationTips(data.negotiation_tips); 
// })



// Link the button click to a function
document.getElementById('send-chat-btn').addEventListener('click', sendMessage);

// Also allow pressing "Enter" to send
document.getElementById('chat-input').addEventListener('keypress', function (e) {
    if (e.key === 'Enter') {
        sendMessage();
    }
});


 
// Change this function in your app.js
async function sendMessage() {
   document.getElementById('chat-history').innerText = "Chat here with your Guardian....";
    const input = document.getElementById('chat-input');
    const message = input.value.trim();
    if (!message) return;

    appendMessage("You", message, "right");
    input.value = ""; 

      let botResponse = "Typing.....";
          appendMessage( "(" ,botResponse, "left");

    try {
        const response = await fetch('/chat', { 
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ question: message })
        });

        // Get as text first to debug
        const text = await response.text();
        if (!text) throw new Error("Empty response from server");

        const data = JSON.parse(text);
        console.log("Parsed Data:", data);
        


         botResponse = "I'm sorry, I couldn't process that.";

        // Check various JSON structures Gemini might return
        if (data.answer) {
            botResponse = data.answer;
        } else if (data.candidates && data.candidates[0].content && data.candidates[0].content.parts) {
            botResponse = data.candidates[0].content.parts[0].text;
        }

        appendMessage("Guardian", botResponse, "left");
      
    } catch (err) {
        console.error("Chat failed:", err);
        appendMessage("Guardian", "Analysis failed. Please check if the server is outputting errors.", "left");
    }



}
 

// ADD THIS: Your app.js was missing the function to show messages
function appendMessage(sender, text, side) {
    const history = document.getElementById('chat-history');
    const msgDiv = document.createElement('div');
    msgDiv.style.textAlign = side;
    msgDiv.style.margin = "10px 0";
    
    const bgColor = (side === "right") ? "#007bff" : "#398804";
    const textColor = (side === "right") ? "white" : "white";
    
    msgDiv.innerHTML = `<span style="background:${bgColor}; color:${textColor}; padding:8px 12px; border-radius:10px; display:inline-block; max-width:80%;">
        <strong>${sender}:</strong> ${text}</span>`;
    
    history.appendChild(msgDiv);
    history.scrollTop = history.scrollHeight;
}
function displayAnalysis(data) {
    // Update the UI with data from your C++ backend
    setRisk(data.risk_score);
    document.getElementById('risk-value').innerText = (data.risk_score || "0") + "/100";
    document.getElementById('tips-container').innerText = data.negotiation_tips || "No tips found.";
}
