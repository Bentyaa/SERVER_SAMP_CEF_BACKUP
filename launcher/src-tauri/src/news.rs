use serde::{Deserialize, Serialize};
use std::time::Duration;

const EMBEDDED_SAMPLE_NEWS: &str = include_str!("../../sample-cdn/news.json");

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct NewsItem {
    pub id: String,
    pub date: String,
    pub tag: String,
    pub title: String,
    pub summary: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct NewsFeed {
    pub items: Vec<NewsItem>,
}

pub fn fetch_news(news_url: &str) -> NewsFeed {
    if !news_url.trim().is_empty() {
        if let Ok(client) = reqwest::blocking::Client::builder()
            .timeout(Duration::from_secs(5))
            .build()
        {
            if let Ok(resp) = client.get(news_url.trim()).send() {
                if resp.status().is_success() {
                    if let Ok(feed) = resp.json::<NewsFeed>() {
                        return feed;
                    }
                }
            }
        }
    }

    serde_json::from_str(EMBEDDED_SAMPLE_NEWS).unwrap_or(NewsFeed { items: vec![] })
}
