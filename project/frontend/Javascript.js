class SearchEngine {
    constructor() {
        this.searchBtn = document.getElementById('search-btn');
        this.directoryInput = document.getElementById('directory');
        this.patternInput = document.getElementById('pattern');
        this.queryInput = document.getElementById('query');
        this.caseSensitiveCheckbox = document.getElementById('case-sensitive');
        this.wholeWordCheckbox = document.getElementById('whole-word');
        this.progressDiv = document.getElementById('progress');
        this.progressFill = document.getElementById('progress-fill');
        this.progressText = document.getElementById('progress-text');
        this.resultsDiv = document.getElementById('results');
        this.resultsList = document.getElementById('results-list');
        this.statsDiv = document.getElementById('stats');
        this.errorDiv = document.getElementById('error');
        
        this.searchBtn.addEventListener('click', () => this.performSearch());
    }
    
    showError(message) {
        this.errorDiv.textContent = message;
        this.errorDiv.style.display = 'block';
        setTimeout(() => {
            this.errorDiv.style.display = 'none';
        }, 5000);
    }
    
    showProgress(processed, total) {
        const percent = (processed / total) * 100;
        this.progressFill.style.width = percent + '%';
        this.progressFill.textContent = Math.round(percent) + '%';
        this.progressText.textContent = `Processing: ${processed} / ${total} files`;
    }
    
    hideProgress() {
        this.progressDiv.style.display = 'none';
    }
    
    displayResults(data) {
        if (data.results.length === 0) {
            this.resultsList.innerHTML = '<div class="loading">No matches found.</div>';
            return;
        }
        
        const stats = data.statistics;
        this.statsDiv.innerHTML = `
            📊 Files Scanned: ${stats.total_files_scanned} | 
            📁 Files with Matches: ${stats.files_with_matches} | 
            🎯 Total Matches: ${stats.total_matches} | 
            ⏱️ Time: ${stats.search_time_ms} ms
        `;
        
        let html = '';
        for (const result of data.results) {
            html += `
                <div class="result-item">
                    <div class="result-file">📄 ${this.escapeHtml(result.file_path)}</div>
                    <div class="result-meta">🎯 Matches: ${result.match_count}</div>
                    <div class="result-lines">📍 Lines: ${result.line_numbers.slice(0, 10).join(', ')}${result.line_numbers.length > 10 ? ' ...' : ''}</div>
                </div>
            `;
        }
        
        this.resultsList.innerHTML = html;
        this.resultsDiv.style.display = 'block';
    }
    
    escapeHtml(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    }
    
    async performSearch() {
        const directory = this.directoryInput.value.trim();
        const pattern = this.patternInput.value.trim();
        const query = this.queryInput.value.trim();
        
        if (!query) {
            this.showError('Please enter a search query');
            return;
        }
        
        // Reset display
        this.resultsDiv.style.display = 'none';
        this.errorDiv.style.display = 'none';
        this.progressDiv.style.display = 'block';
        this.progressFill.style.width = '0%';
        this.searchBtn.disabled = true;
        this.searchBtn.textContent = 'Searching...';
        
        const requestData = {
            directory: directory || '.',
            pattern: pattern || '*',
            query: query,
            case_sensitive: this.caseSensitiveCheckbox.checked,
            whole_word: this.wholeWordCheckbox.checked
        };
        
        try {
            // Simulate progress updates (since we don't have real-time progress from backend)
            let progress = 0;
            const progressInterval = setInterval(() => {
                if (progress < 90) {
                    progress += 10;
                    this.progressFill.style.width = progress + '%';
                    this.progressFill.textContent = progress + '%';
                }
            }, 500);
            
            const response = await fetch('/api/search', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify(requestData)
            });
            
            clearInterval(progressInterval);
            
            if (!response.ok) {
                const error = await response.json();
                throw new Error(error.error || 'Search failed');
            }
            
            const data = await response.json();
            
            this.progressFill.style.width = '100%';
            this.progressFill.textContent = '100%';
            
            setTimeout(() => {
                this.hideProgress();
                this.displayResults(data);
                this.searchBtn.disabled = false;
                this.searchBtn.textContent = '🔎 Start Search';
            }, 500);
            
        } catch (error) {
            this.hideProgress();
            this.showError('Error: ' + error.message);
            this.searchBtn.disabled = false;
            this.searchBtn.textContent = '🔎 Start Search';
        }
    }
}

// Initialize when page loads
document.addEventListener('DOMContentLoaded', () => {
    new SearchEngine();
});