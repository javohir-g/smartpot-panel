# Build from the repository root: docker build -f server/Dockerfile -t qpot-server .
FROM node:22-alpine
WORKDIR /srv/server
COPY server/package*.json ./
RUN npm install --omit=dev
COPY server/server.js ./
COPY app/www /srv/app/www
ENV PORT=3000
EXPOSE 3000
CMD ["node", "server.js"]
