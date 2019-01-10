#!/usr/bin/env Rscript
library(ggplot2)
library(viridis, quietly = TRUE)
library(dplyr, warn.conflicts = FALSE)



args <- commandArgs(trailingOnly = TRUE)

speed_table <- read.csv(
    file = paste(args[1], "_speed.csv", sep = ""),
    stringsAsFactors = F,
    strip.white = T,
    colClasses =
        c("channel" = "character", "data" = "numeric", "speed" = "numeric")
)

if (args %in% "flush_and_reload"){
    y_max <- 1400
} 
if (args %in% "flush_and_flush"){
    y_max <- 200
}
if (args %in% "prime_and_probe"){
    y_max <- 150
}

table <- speed_table %>%
    filter(speed != 0) %>%
    mutate( data = data * as.numeric(channel))

speed_plot <- ggplot() +
    geom_line(data = table, size = 1,
              aes(x = data, y = speed, col = channel)) +
    labs(x = "Data Segment Size [bit]",
         y = "Speed [KiB/s]", color = "#channels") +
    scale_color_viridis(discrete = TRUE, option = "C", direction = -1) +
    ylim(0,y_max) +
    theme_minimal() +
    theme(text = element_text(size = 20))
    

ggsave(paste(args[1], "_speed.pdf", sep = ""),
       speed_plot, height = 7, width = 14, device = cairo_pdf)
